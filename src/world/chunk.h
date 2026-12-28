#pragma once

#include "blocks/block.h"
#include <memory>
#include "graphics/LightTexture.h"

#define CHUNK_W 16
#define CHUNK_H 16
#define CHUNK_D 16
#define CHUNK_BLOCKS (CHUNK_W * CHUNK_H * CHUNK_D)

// [(Y*D+Z) * W + X]

class Chunk{
    public:
        int x, y, z;
        unsigned int blocksIds[CHUNK_BLOCKS];
        std::unique_ptr<LightVolume> light;
        LightTexture lightTexture;
        uint8_t faceMask = 0;
        bool lightDirty = true;
        bool lightingReady = false;
        // Replacing the ticket cancels outstanding jobs, including on eviction.
        std::shared_ptr<int> ticket = std::make_shared<int>(0);
        bool queued = false;
        void invalidateLight() {
            if (queued) ticket = std::make_shared<int>(0);
            queued = lightingReady = false;
        }
        bool modified = true;
        bool ready = false;
        bool edited = false;
        Chunk(int x, int y, int z);
        ~Chunk();

        bool isEmpty();

};