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
        bool lightDirty = true;
        bool lightingReady = false;
        uint64_t revision = 0;
        bool modified = true;
        bool ready = false;
        bool edited = false;
        Chunk(int x, int y, int z);
        ~Chunk();

        bool isEmpty();

};