#pragma once
#include <vector>

#include "graphics/mesh.h"
#include "blocks/block.h"
#include "world/chunk.h"

class BlockRenderer {
    std::vector<unsigned int> buffer = std::vector<unsigned int>(CHUNK_BLOCKS * 24);
    unsigned quadIndices = 0;

    public:
        BlockRenderer();
        ~BlockRenderer();
        BlockRenderer(const BlockRenderer&) = delete;
        std::tuple<float, float, float, float> calculateUV(resources::ResourceLocation *location);

        Mesh* render(Chunk* chunk, const Chunk** chunks, bool ambientOcclusion = true);

};
