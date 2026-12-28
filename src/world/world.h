#pragma once

#include <memory>
#include "WorldTime.h"
#include "world/lighting/LightEngine.h"

#include "graphics/shader.h"
#include "graphics/texture.h"
#include "graphics/mesh.h"
#include "graphics/BlockRenderer.h"
#include "world/chunks.h"
#include "entities/player/player.h"
#include "engine/camera/CameraManager.h"
#include "blocks/blocks.h"
#include "graphics/atlas.h"
#include "world/generation.h"
#include "world/ChunkGenerator.h"
#include "files/WorldFiles.h"


class World{
    Shader* shader;
    Texture* texture;

    BlockRenderer blockRenderer;
    WorldFiles worldFiles = WorldFiles("./world/overworld/", size_t(24*1024*1024));


    public:
        lighting::LightEngine lights{&worldFiles};
        WorldLightingSettings settings;
        WorldTime clock;
        int renderDistance = 16; // Horizontal half-width in chunks
        int lightMode = 0;
        bool disableAO = false;
        struct LightingStats {
            double cpuMs = 0, uploadMs = 0, lastJobMs = 0;
            int pending = 0, dirty = 0, volumes = 0, textures = 0;
        } stats;
        double cpuBudget = 2, uploadBudget = 2;
        void relight();
        explicit World(int maxRenderDistance = 512);
        ~World();

        void update(float delta, bool controlPlayer = true);
        void draw();
        void save();
        void reRenderChunks();
        void shutdownGenerator();

        Chunks* getChunks() { return chunks.get(); }
        entity::player::Player* getPlayer() { return player.get(); }

        const float Gravity = 32;
    
    private:
        std::vector<std::pair<int,size_t>> drawOrder;
        std::vector<size_t> visibleWater;
        bool refreshLights = true;
        void processLights(glm::vec3 position);
        std::vector<std::pair<float,Chunk*>> candidates;
        std::unique_ptr<Chunks> chunks;
        std::unique_ptr<ChunkGenerator> chunkGenerator;
        std::unique_ptr<entity::player::Player> player;
};
