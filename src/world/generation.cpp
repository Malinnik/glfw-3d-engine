#include "generation.h"

#include "glm/glm.hpp"
#include "glm/gtc/noise.hpp"
#include <algorithm>
#include <iostream>

#include "blocks/blocks.h"
#include "blocks/block.h"
#include "world/chunk.h"

float WorldGenerator::getTerrainHeight(int x, int z)
{
    float height = 0.0f;

    float baseFrequency = 0.01f;
    float amplitude = 40.0f;
    float persistance = 0.5f;

    int octaves = 6;
    float freq = baseFrequency;
    float amp = amplitude;


    for (int i = 0; i < octaves; i++)
    {
        float noiseValue = glm::perlin(glm::vec2(x * freq, z * freq));
        float normalizedNoise = (noiseValue + 1.0f) * 0.5f;

        height += normalizedNoise * amp;

        freq *= 2.0f;
        amp *= persistance;
    }

    height += 32.0f;
    return height;
}

inline float WorldGenerator::getBiomeAdjustedHeight(int x, int y, int z) {
    // Шум для определения биома (низкая частота)
    glm::vec2 biomeCoord(x * 0.001f, z * 0.001f);
    float biomeNoise = glm::perlin(biomeCoord);
    
    // Шум для высоты (средняя частота)
    glm::vec2 heightCoord(x * 0.01f, z * 0.01f);
    float baseHeight = glm::perlin(heightCoord);
    
    // Шум для деталей (высокая частота)
    glm::vec2 detailCoord(x * 0.05f, z * 0.05f);
    float detailNoise = glm::perlin(detailCoord);
    
    // Комбинируем с весами
    float height = 0.0f;
    
    if (biomeNoise > 0.5f) {
        // Горы
        height = 80.0f + baseHeight * 50.0f + detailNoise * 10.0f;
    }
    else if (biomeNoise > 0.0f) {
        // Холмы
        height = 60.0f + baseHeight * 30.0f + detailNoise * 5.0f;
    }
    else {
        // Равнины
        height = 50.0f + baseHeight * 10.0f + detailNoise * 2.0f;
    }
    
    // Добавляем дополнительные особенности
    // Пещеры (используем 3D шум)
    if (y < height - 10) {
        glm::vec3 caveCoord(x * 0.05f, y * 0.1f, z * 0.05f);
        float caveNoise = glm::perlin(caveCoord);
        return caveNoise;
        // if (caveNoise > 0.7f) return AIR_BLOCK;  // Пещера
    }
    
    return height;
}

int WorldGenerator::getBlockType(int x, int y, int z)
{
    float height = WorldGenerator::getTerrainHeight(x, z);
    
    if (y > height) {
        // Над поверхностью
        if (y < 64) return blocks::WATER_BLOCK->id;  // Вода ниже уровня моря
        return blocks::AIR_BLOCK->id;                // Воздух
    }
    else if (y > height - 1) {
        // Поверхностный слой
        if (y > 90) return blocks::SNOW_BLOCK->id;   // Снег на вершинах
        if (y > 80) return blocks::COBBLESTONE_BLOCK->id;  // Камень на высоте
        return blocks::GRASS_BLOCK->id;                   // Трава
    }
    else if (y > height - 4) {
        // Подпочвенный слой
        return blocks::DIRT_BLOCK->id;
    }
    else {
        // Глубокие слои
        return blocks::COBBLESTONE_BLOCK->id;
    }
}

void WorldGenerator::generate(unsigned int* blockIds, int cx, int cy, int cz)
{
    // Pre-compute heights for all X,Z columns to avoid redundant calls
    // getTerrainHeight is expensive (6 octaves of perlin noise)
    // Six normalized octaves plus the base offset fit safely within these bounds.
    if (cy * CHUNK_H >= 128 || (cy + 1) * CHUNK_H <= 16) {
        std::fill_n(blockIds, CHUNK_BLOCKS, cy > 0 ? blocks::AIR_BLOCK->id : blocks::COBBLESTONE_BLOCK->id);
        return;
    }
    // Vertical chunks share the same terrain. Keep a bounded cache per worker
    // to avoid locking while evaluating the six Perlin octaves.
    struct HeightMap {
        bool valid = false;
        int x, z;
        float values[CHUNK_W * CHUNK_D];
    };
    static thread_local HeightMap maps[256];
    auto& map = maps[(unsigned(cx) * 73u + unsigned(cz) * 151u) % 256];
    if (!map.valid || map.x != cx || map.z != cz) {
        map.valid = true;
        map.x = cx;
        map.z = cz;
        for (int z = 0; z < CHUNK_D; ++z)
            for (int x = 0; x < CHUNK_W; ++x)
                map.values[z * CHUNK_W + x] = getTerrainHeight(x + cx * CHUNK_W, z + cz * CHUNK_D);
    }

    // Now generate blocks using cached heights
    for (int z = 0; z < CHUNK_D; z++)
    {
        for (int x = 0; x < CHUNK_W; x++)
        {
            float height = map.values[z * CHUNK_W + x];

            for (int y = 0; y < CHUNK_H; y++)
            {
                int real_y = y + cy * CHUNK_H;

                // Inline getBlockType logic to avoid function call with redundant height computation
                unsigned int id;

                if (real_y > height)
                {
                    // Above terrain
                    if (real_y < 64)
                        id = blocks::WATER_BLOCK->id;
                    else
                        id = blocks::AIR_BLOCK->id;
                }
                else if (real_y > height - 1)
                {
                    // Surface layer
                    if (real_y > 90)
                        id = blocks::SNOW_BLOCK->id;
                    else if (real_y > 80)
                        id = blocks::COBBLESTONE_BLOCK->id;
                    else
                        id = blocks::GRASS_BLOCK->id;
                }
                else if (real_y > height - 4)
                {
                    // Dirt layer
                    id = blocks::DIRT_BLOCK->id;
                }
                else
                {
                    // Deep stone
                    id = blocks::COBBLESTONE_BLOCK->id;
                }

                blockIds[(y * CHUNK_D + z) * CHUNK_W + x] = id;
            }
        }
    }
}

void WorldGenerator::generate_v2(unsigned int* blockIds, int cx, int cy, int cz){
	for (int z = 0; z < CHUNK_D; z++){
		for (int x = 0; x < CHUNK_W; x++){
			int real_x = x + cx * CHUNK_W;
			int real_z = z + cz * CHUNK_D;
			float height = glm::perlin(glm::vec3(real_x*0.0125f,real_z*0.0125f, 0.0f));
			height += glm::perlin(glm::vec3(real_x*0.025f,real_z*0.025f, 0.0f))*0.5f;
			height *= 0.1f;
			height += 0.05f;
			for (int y = 0; y < CHUNK_H; y++){
				int real_y = y + cy * CHUNK_H;
				float noise = height;
				int id = (noise / std::fmax(0.01f, real_y*0.1f + 0.1f)) > 0.1f ? 1 : 0;
				if (real_y <= 2)
					id = 2;

				if (id == 0 && real_y == 14 && height <= 0.01f)
					id = 1;
				blockIds[(y * CHUNK_D + z) * CHUNK_W + x] = id;
			}
		}
	}
}
