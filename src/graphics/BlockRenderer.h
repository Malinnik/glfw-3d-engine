#pragma once
#include <vector>

#include "graphics/mesh.h"
#include "blocks/block.h"
#include "world/chunk.h"

class BlockRenderer {
    std::vector<unsigned int> buffer = std::vector<unsigned int>(CHUNK_BLOCKS * 36);

    public:
        std::tuple<float, float, float, float> calculateUV(resources::ResourceLocation *location);

        Mesh* render(Chunk* chunk, const Chunk** chunks, bool ambientOcclusion = true);

};
