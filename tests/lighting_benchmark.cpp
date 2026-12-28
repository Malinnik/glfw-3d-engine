// Run from a disposable working directory containing assets/.
#include <glad/glad.h>
#include "window/window.h"
#include "world/WorldManager.h"
#include <chrono>
#include <cstdio>
#include <filesystem>

int main() {
    if (std::filesystem::exists("world/overworld")) return 2;
    if (!glfwInit()) return 3;
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    Window window;
    glfwSwapInterval(0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    auto& manager = WorldManager::instance();
    auto world = manager.createWorld<World>();
    auto camera = world->getPlayer()->getCamera();
    camera->position = {0,92,0};
    camera->rotate(-.42f,0,0);
    auto chunks = world->getChunks();
    using Timer = std::chrono::steady_clock;
    auto start = Timer::now();
    int frames=0;
    for (;;) {
        chunks->update();
        world->draw();
        int ready=0;
        for (size_t i=0;i<chunks->volume;++i)
            ready += chunks->chunks[i] && chunks->chunks[i]->ready;
        ++frames;
        if (std::chrono::duration<double>(Timer::now()-start).count()>120) return 4;
        if (ready != chunks->volume) continue;
#ifndef BASELINE
        if (world->stats.dirty || world->stats.pending) continue;
#endif
        break;
    }
    glFinish();
    auto loaded = Timer::now();
    for (int i=0;i<240;++i) { chunks->update(); world->draw(); }
    glFinish();
    auto end = Timer::now();
    printf("BENCH %s load=%.3fs frames=%d static=%.2ffps GL=%u\n",glGetString(GL_RENDERER),
        std::chrono::duration<double>(loaded-start).count(),frames,
        240/std::chrono::duration<double>(end-loaded).count(),glGetError());
#ifndef BASELINE
    std::printf("VOLUMES %d CPU / %d GPU, %zu bytes each\n",world->stats.volumes,
                world->stats.textures,sizeof(LightVolume));
    camera->position = {.5f,101.5f,.5f};
    camera->rotation = glm::mat4(1);
    camera->rotate(0,0,0);
    auto settle = [&]() {
        auto from = Timer::now();
        do {
            chunks->update();
            world->draw();
            if (std::chrono::duration<double>(Timer::now()-from).count()>30) return false;
        } while (world->stats.dirty || world->stats.pending || !chunks->getChunk(0,6,-1) || !chunks->getChunk(0,6,-1)->light);
        return true;
    };
    auto pixel = [&]() {
        std::array<unsigned char,4> rgb{};
        int width,height;
        glfwGetFramebufferSize(Window::window,&width,&height);
        glReadPixels(width/2+20,height/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgb.data());
        return rgb;
    };
    chunks->set(0,101,-4,blocks::SNOW_BLOCK->id);
    if (!settle()) return 5;
    auto day = pixel();
    world->clock.timeOfDay=0;
    world->draw();
    auto night = pixel();
    for (int i=0;i<48;++i) {
        chunks->set(0,101,-4,i%2 ? 0 : blocks::NAME_TO_ID.at("lamp_green"));
        world->draw();
    }
    chunks->set(0,101,-4,blocks::NAME_TO_ID.at("lamp_red"));
    if (!settle()) return 6;
    const auto lit = pixel();
    if (lit[0]<200 || lit[0]<2*lit[1] || lit[0]<2*lit[2]) return 9;
    // Isolate emission from the blue tint of the night sky.
    world->lightMode = 2;
    world->draw();
    auto red = pixel();
    printf("PIXELS day=%d night=%d lamp=%d,%d,%d\n",day[0],night[0],red[0],red[1],red[2]);
    if (day[0]<=night[0] || red[0]<100 || red[1]>10 || red[2]>10) return 7;
    for (int i=0; i<10; ++i) {
        camera->position.x = i%2 ? -1024.f : 1024.f;
        chunks->update();
        world->draw();
    }
    camera->position.x = .5f;
    world->draw();
    if (!settle() || pixel()!=red || glGetError()) return 8;
    std::puts("PASS lighting render");

    // A two-block pool straddling a negative chunk boundary. The solid
    // behind it must remain visible through the same amount of water
    // regardless of which chunk is submitted first.
    camera->position.z = -12.5f;
    world->lightMode = 3;
    while (!chunks->getChunk(0,6,-2) || !chunks->getChunk(0,6,-2)->ready) {
        if (std::chrono::duration<double>(Timer::now()-start).count()>120) return 10;
        chunks->update();
        world->draw();
    }
    auto water = blocks::WATER_BLOCK->id;
    auto snow = blocks::SNOW_BLOCK->id;
    chunks->set(0,101,-18,snow);
    if (!settle()) return 11;
    auto dry = pixel();
    chunks->set(0,101,-16,water);
    if (!settle()) return 12;
    auto one = pixel();
    chunks->set(0,101,-17,water);
    if (!settle()) return 13;
    auto two = pixel();
    if (one==dry || one!=two) return 14;
    chunks->set(0,101,-18,blocks::DIRT_BLOCK->id);
    if (!settle() || pixel()==two) return 15;

    chunks->set(0,101,-18,0);
    chunks->set(0,101,-15,snow);
    camera->position.z = -19.5f;
    camera->rotate(0,glm::radians(180.f),0);
    if (!settle()) return 16;
    auto opposite = pixel();
    if (opposite==dry || opposite[2]<=opposite[0]) return 17;

    chunks->set(0,101,-15,0);
    chunks->set(0,101,-14,snow);
    camera->position.z = -16.5f;
    if (!settle()) return 18;
    auto inside = pixel();
    if (inside[2]<=inside[0] || glGetError()) return 19;
    std::puts("PASS water across chunks, opaque background and underwater view");
#endif
    manager.clearWorlds();
}
