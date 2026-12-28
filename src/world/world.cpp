#include "world.h"
#include "loaders/image/png_loader.h"
#include <glad/glad.h>
#include "glm/glm.hpp"
#include "glm/ext.hpp"
#include <loguru.hpp>


World::World()
{
    blocks::initializeBlocks();
    Atlas::build();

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
    chunks = std::make_unique<Chunks>(16*2,8,16*2, 0,0,0);
    chunkGenerator = std::make_unique<ChunkGenerator>(&worldFiles);
    chunks->onEdit = [this](Chunk& changed) {
        worldFiles.put(reinterpret_cast<const char*>(changed.blocksIds),changed.x,changed.y,changed.z);
        lights.invalidate(changed.x,changed.z);
        for (int dx=-1; dx<=1; ++dx) for (int dz=-1; dz<=1; ++dz)
            for (unsigned y=0; y<chunks->h; ++y)
                if (Chunk* c = chunks->getChunk(changed.x+dx,chunks->oy+int(y),changed.z+dz))
                    c->lightingReady = false;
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

void World::draw()
{
    Camera* camera = CameraManager::instance().getActiveCamera();
    if (!camera) return;
    camera->updateFrustum();

    auto day = clock.sample(settings,camera->position.y);
    glClearColor(day.sky.x,day.sky.y,day.sky.z,1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    
    chunks->setCenter(camera->position.x, camera->position.y, camera->position.z);
    chunks->_buildMeshes(&blockRenderer);
    chunks->loadVisible(&worldFiles);

    shader->use();
    shader->uniformFloat("u_sunBrightness",day.brightness);
    shader->uniformVec3("u_sunColor",day.sun);
    // ensure texture unit 0 active and sampler points to it
    glActiveTexture(GL_TEXTURE0);
    texture->bind();
    shader->uniformInt("u_texture0", 0);
    shader->uniformInt("u_vertices", 1);
    shader->uniformInt("u_light", 2);
    shader->uniformMatrix("projview", camera->getProjection()*camera->getView());
    mat4 model(1.0f);
    // player->onRender();
    for (size_t i = 0; i < chunks->volume; i++){
        Chunk* chunk = chunks->chunks[i];
        if (chunk == nullptr)
            continue;
        Mesh* mesh = chunks->meshes[i];
        if (mesh == nullptr)
            continue;

        //Отсечение невидимых чанков
        glm::vec3 chunkMin = glm::vec3(chunk->x * CHUNK_W, chunk->y * CHUNK_H, chunk->z * CHUNK_D);
        glm::vec3 chunkMax = chunkMin + glm::vec3(CHUNK_W, CHUNK_H, CHUNK_D);
        if (!camera->frustum.isAABBVisible(chunkMin, chunkMax)) {
            continue;
        }

        if (!chunk->lightingReady) {
            chunk->light = lights.solve(chunk->x,chunk->y,chunk->z,settings);
            chunk->lightingReady = chunk->lightDirty = true;
        }
        chunk->lightTexture.bind(*chunk->light,chunk->lightDirty);
        chunk->lightDirty = false;
        model = glm::translate(mat4(1.0f), vec3(chunk->x*CHUNK_W+0.5f, chunk->y*CHUNK_H+0.5f, chunk->z*CHUNK_D+0.5f));
        shader->uniformMatrix("model", model);
        mesh->draw(GL_TRIANGLES);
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
}


void World::reRenderChunks(){
    chunks->_buildMeshes(&blockRenderer);
}

void World::shutdownGenerator()
{
    if (chunks) {
        ChunkGenerator* gen = chunks->getGenerator();
        if (gen) gen->shutdown();
    }
}
