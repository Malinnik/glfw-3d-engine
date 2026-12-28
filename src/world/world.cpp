#include "world.h"
#include <chrono>
#include <algorithm>
#include "loaders/image/png_loader.h"
#include <glad/glad.h>
#include "glm/glm.hpp"
#include "glm/ext.hpp"
#include <loguru.hpp>


World::World(int maxRenderDistance)
{
    blocks::initializeBlocks();
    Atlas::build();
    clock.load(worldFiles.root(),settings);
    lights.loadCache();

    shader = new Shader("./assets/shaders/block.vert", "./assets/shaders/block.frag");
    texture = Atlas::textureAtlas;
    int playerY = WorldGenerator::getTerrainHeight(0, 0) + 1;

    player = std::make_unique<entity::player::Player>(Transform(0, playerY, 0));
    int slot = 0;
    for (const auto& [id, name] : blocks::REGISTRY) {
        if (id == blocks::AIR_BLOCK->id) continue;
        if (id == blocks::GRASS_BLOCK->id) player->selected = slot;
        player->hotbar[slot++] = id;
        if (slot == player->slotCount) break;
    }
    maxRenderDistance = std::clamp(maxRenderDistance,16,1024);
    chunks = std::make_unique<Chunks>(maxRenderDistance*2,8,maxRenderDistance*2, 0,0,0);
    player->getCamera()->farPlane = std::max(400.f, 1.5f * renderDistance * CHUNK_W);
    // Indices stay camera-relative when the streaming window moves.
    // Submit near surfaces first so distant fragments can fail depth early.
    for (size_t i=0;i<chunks->volume;++i) {
        int x = int(i%chunks->w)-int(chunks->w/2);
        int z = int(i/chunks->w%chunks->d)-int(chunks->d/2);
        int y = int(i/(chunks->w*chunks->d))-int(chunks->h/2);
        drawOrder.emplace_back(x*x+y*y+z*z,i);
    }
    std::sort(drawOrder.begin(),drawOrder.end());
    chunkGenerator = std::make_unique<ChunkGenerator>(&worldFiles,lights);
    chunks->onEdit = [this](Chunk& changed) {
        worldFiles.put(reinterpret_cast<const char*>(changed.blocksIds),changed.x,changed.y,changed.z);
        lights.invalidate(changed.x,changed.z);
        for (int dx=-1; dx<=1; ++dx) for (int dz=-1; dz<=1; ++dz)
            for (unsigned y=0; y<chunks->h; ++y)
                if (Chunk* c = chunks->getChunk(changed.x+dx,chunks->oy+int(y),changed.z+dz))
                    c->invalidateLight();
    };
    chunks->setWorldFiles(&worldFiles);
    chunks->setGenerator(chunkGenerator.get());

    CameraManager::instance().pushCamera(player->getCamera());
    // CameraManager::instance().pushCamera(player.get)

}

World::~World()
{
    delete shader;
    delete texture;
}

void World::update(float delta, bool controlPlayer)
{
    clock.update(delta,settings);
    if (player && controlPlayer)
        player->onUpdate(delta);

    chunks->update();
}

namespace {
using Timer = std::chrono::steady_clock;
double elapsed(Timer::time_point start) {
    return std::chrono::duration<double,std::milli>(Timer::now()-start).count();
}
}

void World::relight() {
    refreshLights = true;
    for (size_t i=0;i<chunks->volume;++i)
        if (auto c = chunks->chunks[i]; c && c->ready) c->invalidateLight();
}

void World::processLights(glm::vec3 position) {
    auto start = Timer::now();
    LightingJob job;
    while (elapsed(start)<cpuBudget && chunkGenerator->pollLight(job)) {
        if (job.task.ticket.expired()) continue;
        auto c = chunks->getChunk(job.task.x,job.task.y,job.task.z);
        if (!c || c->ticket != job.task.ticket.lock()) continue;
        c->queued = false;
        c->light = std::move(job.result);
        c->lightingReady = c->lightDirty = true;
        stats.lastJobMs = job.elapsed;
    }

    candidates.clear();
    stats.dirty = stats.volumes = stats.textures = 0;
    for (size_t i=0;i<chunks->volume;++i) {
        Chunk* c = chunks->chunks[i];
        if (!c || !c->ready) continue;
        stats.volumes += bool(c->light);
        stats.textures += c->lightTexture.allocated();
        if (c->lightingReady || !chunks->meshes[i]) continue;
        ++stats.dirty;
        if (c->queued) continue;
        auto delta = glm::vec3(c->x,c->y,c->z)*16.f + 8.f - position;
        candidates.emplace_back(glm::dot(delta,delta),c);
    }
    int limit = std::min<int>(48-chunkGenerator->pendingLights.load(),int(candidates.size()));
    if (limit>0) {
        std::partial_sort(candidates.begin(),candidates.begin()+limit,candidates.end());
        for (int i=0;i<limit && (i==0 || elapsed(start)<cpuBudget);++i)
            chunkGenerator->requestLight(*candidates[i].second,settings);
    }
    stats.pending = chunkGenerator->pendingLights;
    stats.cpuMs = elapsed(start);
    stats.uploadMs = 0;
}

void World::draw()
{
    Camera* camera = CameraManager::instance().getActiveCamera();
    if (!camera) return;
    camera->farPlane = std::max(400.f, 1.5f * renderDistance * CHUNK_W);
    camera->updateFrustum();

    auto day = clock.sample(settings,camera->position.y);
    glClearColor(day.sky.x,day.sky.y,day.sky.z,1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    
    chunks->setCenter(camera->position.x, camera->position.y, camera->position.z);
    refreshLights |= chunks->meshesDirty;
    chunks->_buildMeshes(&blockRenderer);
    chunks->loadVisible(&worldFiles);
    if (refreshLights || stats.dirty || stats.pending) {
        refreshLights = false;
        processLights(camera->position);
    } else {
        stats.cpuMs = stats.uploadMs = 0;
    }

    shader->use();
    shader->uniformFloat("u_sunBrightness",day.brightness);
    shader->uniformVec3("u_sunColor",day.sun);
    shader->uniformInt("u_mode",lightMode);
    shader->uniformInt("u_disableAO",disableAO);
    // ensure texture unit 0 active and sampler points to it
    glActiveTexture(GL_TEXTURE0);
    texture->bind();
    shader->uniformInt("u_texture0", 0);
    shader->uniformInt("u_vertices", 1);
    shader->uniformInt("u_light", 2);
    shader->uniformMatrix("projview", camera->getProjection()*camera->getView());
    mat4 model(1.0f);
    visibleWater.clear();
    const int centerX = chunks->ox + int(chunks->w / 2);
    const int centerZ = chunks->oz + int(chunks->d / 2);
    for (auto [distance,i] : drawOrder) {
        Chunk* chunk = chunks->chunks[i];
        if (chunk == nullptr)
            continue;
        Mesh* mesh = chunks->meshes[i];
        if (mesh == nullptr)
            continue;
        // Match the even-sized streaming window at the maximum distance.
        if (chunk->x < centerX - renderDistance || chunk->x >= centerX + renderDistance ||
            chunk->z < centerZ - renderDistance || chunk->z >= centerZ + renderDistance)
            continue;

        //Отсечение невидимых чанков
        glm::vec3 chunkMin = glm::vec3(chunk->x * CHUNK_W, chunk->y * CHUNK_H, chunk->z * CHUNK_D);
        glm::vec3 chunkMax = chunkMin + glm::vec3(CHUNK_W, CHUNK_H, CHUNK_D);
        // Skip whole meshes whose normals all face away from the camera.
        // This rejects the outside walls of the streamed volume underground.
        const auto eye = camera->position;
        unsigned facing = (eye.y>chunkMin.y) | ((eye.y<chunkMax.y)<<1)
                        | ((eye.x>chunkMin.x)<<2) | ((eye.x<chunkMax.x)<<3)
                        | ((eye.z>chunkMin.z)<<4) | ((eye.z<chunkMax.z)<<5);
        if (!mesh->hasWater() && !(chunk->faceMask & facing)) continue;
        if (!camera->frustum.isAABBVisible(chunkMin, chunkMax)) {
            continue;
        }

        if (!chunk->light) continue;
        bool upload = chunk->lightDirty || !chunk->lightTexture.allocated();
        if (upload && stats.uploadMs >= uploadBudget) {
            if (!chunk->lightTexture.allocated()) continue;
            upload = false;
        }
        if (upload) {
            auto start = Timer::now();
            if (!chunk->lightTexture.allocated()) ++stats.textures;
            chunk->lightTexture.bind(*chunk->light,true);
            stats.uploadMs += elapsed(start);
            chunk->lightDirty = false;
        } else {
            chunk->lightTexture.bind(*chunk->light,false);
        }
        model = glm::translate(mat4(1.0f), vec3(chunk->x*CHUNK_W+0.5f, chunk->y*CHUNK_H+0.5f, chunk->z*CHUNK_D+0.5f));
        shader->uniformMatrix("model", model);
        mesh->draw(GL_TRIANGLES);
        if (mesh->hasWater()) visibleWater.push_back(i);
    }

    if (!visibleWater.empty()) {
        auto drawWater = [&] {
            for (size_t i : visibleWater) {
                auto c = chunks->chunks[i];
                c->lightTexture.bind(*c->light,false);
                auto origin = vec3(c->x*CHUNK_W,c->y*CHUNK_H,c->z*CHUNK_D) + .5f;
                shader->uniformMatrix("model", glm::translate(mat4(1.f),origin));
                chunks->meshes[i]->drawWater();
            }
        };

        // Resolve the nearest water surface against the completed opaque
        // scene. Blend it once, even when looking through several chunks.
        glDisable(GL_CULL_FACE);
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
        drawWater();
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_EQUAL);
        drawWater();
        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);
        glEnable(GL_CULL_FACE);
    }

    player->onRender();

}

void World::save(){
    LOG_F(INFO, "Saving world...");
    for (unsigned int i = 0; i < chunks->volume; i++){
		Chunk* chunk = chunks->chunks[i];
		if (!chunk || !chunk->edited)
			continue;
        worldFiles.put((const char*)chunk->blocksIds, chunk->x, chunk->y, chunk->z);
	}
    worldFiles.write();
    lights.saveCache();
    if (!clock.save(worldFiles.root(),settings))
        LOG_F(ERROR,"Cannot save world lighting settings");
}


void World::reRenderChunks(){
    refreshLights = chunks->meshesDirty = true;
    chunks->_buildMeshes(&blockRenderer);
}

void World::shutdownGenerator()
{
    if (chunks) {
        ChunkGenerator* gen = chunks->getGenerator();
        if (gen) gen->shutdown();
    }
}
