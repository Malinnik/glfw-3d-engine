#include <math.h>
#include "glm/glm.hpp"
#include "glm/gtc/noise.hpp"
#include "chunk.h"
#include "blocks/block.h"
#include "world/generation.h"

#include "loguru.hpp"
#include "fmt/format.h"

Chunk::Chunk(int xpos, int ypos, int zpos) : x(xpos), y(ypos), z(zpos)
{
	for (unsigned int i = 0; i < CHUNK_BLOCKS; i++)
		blocksIds[i] = 0;
}

Chunk::~Chunk()
{
}

bool Chunk::isEmpty()
{
    for (auto id : blocksIds)
        if (id != 0) return false;
    return true;
}
