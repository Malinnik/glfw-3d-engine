#include <glad/glad.h>
#include "BlockRenderer.h"
#include "graphics/mesh.h"
#include "blocks/block.h"
#include "blocks/blocks.h"



#define CDIV(X,A) (((X) < 0) ? ((X) / (A) - 1) : ((X) / (A)))
#define LOCAL_NEG(X, SIZE) (((X) < 0) ? ((SIZE)+(X)) : (X))
#define LOCAL(X, SIZE) ((X) >= (SIZE) ? ((X) - (SIZE)) : LOCAL_NEG(X, SIZE))
#define IS_CHUNK(X,Y,Z) (GET_CHUNK(X,Y,Z) != nullptr)
#define GET_CHUNK(X,Y,Z) (chunks[((CDIV(Y, CHUNK_H)+1) * 3 + CDIV(Z, CHUNK_D) + 1) * 3 + CDIV(X, CHUNK_W) + 1])

#define BLOCK_ID(X,Y,Z) (GET_CHUNK(X,Y,Z)->blocksIds[(LOCAL(Y, CHUNK_H) * CHUNK_D + LOCAL(Z, CHUNK_D)) * CHUNK_W + LOCAL(X, CHUNK_W)])

static bool occludes(unsigned current, unsigned neighbor) {
    return neighbor != 0 && (neighbor != blocks::WATER_BLOCK->id || current == neighbor);
}

#define IS_BLOCKED(X,Y,Z) (IS_CHUNK(X,Y,Z) && occludes(id, BLOCK_ID(X,Y,Z)))

// Integer corners and atlas grid intersections are both in [0,16].
// High bits: face (3), ambient occlusion (2), face corner (2).
static unsigned packVertex(float X,float Y,float Z,float u,float v,unsigned face,
                           unsigned ao,int x,int y,int z) {
    unsigned a = face < 2 ? X>x : Y>y;
    unsigned b = face < 4 ? Z>z : X>x;
    return unsigned(X+.5f) | (unsigned(Y+.5f)<<5) | (unsigned(Z+.5f)<<10)
         | (unsigned(u*16)<<15) | (unsigned(v*16)<<20) | (face<<25)
         | (ao<<28) | (a<<30) | (b<<31);
}

#define VERTEX(X,Y,Z,U,V,AO) buffer.push_back(packVertex(X,Y,Z,U,V,face,AO,x,y,z))

std::tuple<float, float, float, float> BlockRenderer::calculateUV(resources::ResourceLocation *location)
{
	unsigned int id = location->getID();
	float uvsize = 1.0f/16.0f;
	float u1 = (id % 16) * uvsize;
	float v1 = (id / 16) * uvsize;
	float u2 = u1 + uvsize;
	float v2 = v1 + uvsize;
    return std::tuple<float, float, float, float>(u1, v1, u2, v2);
}

// All quads share the same two triangles. Reuse their two common
// corners so the vertex shader samples the light volume only four times.
BlockRenderer::BlockRenderer() {
    std::vector<unsigned> indices;
    indices.reserve(CHUNK_BLOCKS*36);
    for (unsigned i=0;i<CHUNK_BLOCKS*24;i+=4)
        indices.insert(indices.end(),{i,i+1,i+2,i,i+2,i+3});
    glGenBuffers(1,&quadIndices);
    glBindBuffer(GL_ARRAY_BUFFER,quadIndices);
    glBufferData(GL_ARRAY_BUFFER,indices.size()*sizeof(unsigned),indices.data(),GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER,0);
}

BlockRenderer::~BlockRenderer() {
    glDeleteBuffers(1,&quadIndices);
}

Mesh* BlockRenderer::render(Chunk* chunk, const Chunk** chunks, bool ambientOcclusion){
	chunk->faceMask = 0;
    constexpr unsigned aoFactor = 1;
	opaque.clear();
    water.clear();
	for (int y = 0; y < CHUNK_H; y++){
		for (int z = 0; z < CHUNK_D; z++){
			for (int x = 0; x < CHUNK_W; x++){
				unsigned int id = chunk->blocksIds[(y * CHUNK_D + z) * CHUNK_W + x];
				if (!id){
					continue;
				}

				blocks::Block* block = blocks::get(id);
                if (!block) continue;

				auto& buffer = id == blocks::WATER_BLOCK->id ? water : opaque;
                unsigned face;
				float uvsize = 1.0f/16.0f;
				float u1 = (id % 16) * uvsize;
				float v1 = 1-((1 + id / 16) * uvsize);
				float u2 = u1 + uvsize;
				float v2 = v1 + uvsize;

				// AO values
				unsigned a,b,c,d,e,f,g,h;
				a = b = c = d = e = f = g = h = 0.0f;

				if (!IS_BLOCKED(x,y+1,z)){
					std::tie(u1, v1, u2, v2) = calculateUV(block->textures.up);
					face = 0;
                    chunk->faceMask |= 1u << face;

					if (ambientOcclusion){
						a = IS_BLOCKED(x+1,y+1,z)*aoFactor;
						b = IS_BLOCKED(x,y+1,z+1)*aoFactor;
						c = IS_BLOCKED(x-1,y+1,z)*aoFactor;
						d = IS_BLOCKED(x,y+1,z-1)*aoFactor;

						e = IS_BLOCKED(x-1,y+1,z-1)*aoFactor;
						f = IS_BLOCKED(x-1,y+1,z+1)*aoFactor;
						g = IS_BLOCKED(x+1,y+1,z+1)*aoFactor;
						h = IS_BLOCKED(x+1,y+1,z-1)*aoFactor;
					}

					VERTEX(x - 0.5f, y + 0.5f, z - 0.5f, u2,v1, c+d+e);
					VERTEX(x - 0.5f, y + 0.5f, z + 0.5f, u2,v2, c+b+f);
					VERTEX(x + 0.5f, y + 0.5f, z + 0.5f, u1,v2, a+b+g);

					VERTEX(x + 0.5f, y + 0.5f, z - 0.5f, u1,v1, a+d+h);
				}
				if (!IS_BLOCKED(x,y-1,z)){
					std::tie(u1, v1, u2, v2) = calculateUV(block->textures.down);
					face = 1;
                    chunk->faceMask |= 1u << face;

					if (ambientOcclusion){
						a = IS_BLOCKED(x+1,y-1,z)*aoFactor;
						b = IS_BLOCKED(x,y-1,z+1)*aoFactor;
						c = IS_BLOCKED(x-1,y-1,z)*aoFactor;
						d = IS_BLOCKED(x,y-1,z-1)*aoFactor;

						e = IS_BLOCKED(x-1,y-1,z-1)*aoFactor;
						f = IS_BLOCKED(x-1,y-1,z+1)*aoFactor;
						g = IS_BLOCKED(x+1,y-1,z+1)*aoFactor;
						h = IS_BLOCKED(x+1,y-1,z-1)*aoFactor;
					}

					VERTEX(x - 0.5f, y - 0.5f, z - 0.5f, u1,v1, c+d+e);
					VERTEX(x + 0.5f, y - 0.5f, z - 0.5f, u2,v1, a+d+h);
					VERTEX(x + 0.5f, y - 0.5f, z + 0.5f, u2,v2, a+b+g);

					VERTEX(x - 0.5f, y - 0.5f, z + 0.5f, u1,v2, c+b+f);
				}

				if (!IS_BLOCKED(x+1,y,z)){
					std::tie(u1, v1, u2, v2) = calculateUV(block->textures.right);
					face = 2;
                    chunk->faceMask |= 1u << face;

					if (ambientOcclusion){
						a = IS_BLOCKED(x+1,y+1,z)*aoFactor;
						b = IS_BLOCKED(x+1,y,  z+1)*aoFactor;
						c = IS_BLOCKED(x+1,y-1,z)*aoFactor;
						d = IS_BLOCKED(x+1,y,  z-1)*aoFactor;

						e = IS_BLOCKED(x+1,y-1,z-1)*aoFactor;
						f = IS_BLOCKED(x+1,y-1,z+1)*aoFactor;
						g = IS_BLOCKED(x+1,y+1,z+1)*aoFactor;
						h = IS_BLOCKED(x+1,y+1,z-1)*aoFactor;
					}

					VERTEX(x + 0.5f, y - 0.5f, z - 0.5f, u2,v1, c+d+e);
					VERTEX(x + 0.5f, y + 0.5f, z - 0.5f, u2,v2, d+a+h);
					VERTEX(x + 0.5f, y + 0.5f, z + 0.5f, u1,v2, a+b+g);

					VERTEX(x + 0.5f, y - 0.5f, z + 0.5f, u1,v1, b+c+f);
				}
				if (!IS_BLOCKED(x-1,y,z)){
					std::tie(u1, v1, u2, v2) = calculateUV(block->textures.left);
					face = 3;
                    chunk->faceMask |= 1u << face;

					if (ambientOcclusion){
						a = IS_BLOCKED(x-1,y+1,z)*aoFactor;
						b = IS_BLOCKED(x-1,y,  z+1)*aoFactor;
						c = IS_BLOCKED(x-1,y-1,z)*aoFactor;
						d = IS_BLOCKED(x-1,y,  z-1)*aoFactor;

						e = IS_BLOCKED(x-1,y-1,z-1)*aoFactor;
						f = IS_BLOCKED(x-1,y-1,z+1)*aoFactor;
						g = IS_BLOCKED(x-1,y+1,z+1)*aoFactor;
						h = IS_BLOCKED(x-1,y+1,z-1)*aoFactor;
					}

					VERTEX(x - 0.5f, y - 0.5f, z - 0.5f, u1,v1, c+d+e);
					VERTEX(x - 0.5f, y - 0.5f, z + 0.5f, u2,v1, b+c+f);
					VERTEX(x - 0.5f, y + 0.5f, z + 0.5f, u2,v2, a+b+g);

					VERTEX(x - 0.5f, y + 0.5f, z - 0.5f, u1,v2, d+a+h);
				}

				if (!IS_BLOCKED(x,y,z+1)){
					std::tie(u1, v1, u2, v2) = calculateUV(block->textures.front);
					face = 4;
                    chunk->faceMask |= 1u << face;

					if (ambientOcclusion){
						a = IS_BLOCKED(x,  y+1,z+1)*aoFactor;
						b = IS_BLOCKED(x+1,y,  z+1)*aoFactor;
						c = IS_BLOCKED(x,  y-1,z+1)*aoFactor;
						d = IS_BLOCKED(x-1,y,  z+1)*aoFactor;

						e = IS_BLOCKED(x-1,y-1,z+1)*aoFactor;
						f = IS_BLOCKED(x+1,y-1,z+1)*aoFactor;
						g = IS_BLOCKED(x+1,y+1,z+1)*aoFactor;
						h = IS_BLOCKED(x-1,y+1,z+1)*aoFactor;
					}

					VERTEX(x - 0.5f, y - 0.5f, z + 0.5f, u1,v1, c+d+e);
					VERTEX(x + 0.5f, y - 0.5f, z + 0.5f, u2,v1, b+c+f);
					VERTEX(x + 0.5f, y + 0.5f, z + 0.5f, u2,v2, a+b+g);

					VERTEX(x - 0.5f, y + 0.5f, z + 0.5f, u1,v2, a+d+h);
				}
				if (!IS_BLOCKED(x,y,z-1)){
					std::tie(u1, v1, u2, v2) = calculateUV(block->textures.back);
					face = 5;
                    chunk->faceMask |= 1u << face;

					if (ambientOcclusion){
						a = IS_BLOCKED(x,  y+1,z-1)*aoFactor;
						b = IS_BLOCKED(x+1,y,  z-1)*aoFactor;
						c = IS_BLOCKED(x,  y-1,z-1)*aoFactor;
						d = IS_BLOCKED(x-1,y,  z-1)*aoFactor;

						e = IS_BLOCKED(x-1,y-1,z-1)*aoFactor;
						f = IS_BLOCKED(x+1,y-1,z-1)*aoFactor;
						g = IS_BLOCKED(x+1,y+1,z-1)*aoFactor;
						h = IS_BLOCKED(x-1,y+1,z-1)*aoFactor;
					}

					VERTEX(x - 0.5f, y - 0.5f, z - 0.5f, u2,v1, c+d+e);
					VERTEX(x - 0.5f, y + 0.5f, z - 0.5f, u2,v2, a+d+h);
					VERTEX(x + 0.5f, y + 0.5f, z - 0.5f, u1,v2, a+b+g);

					VERTEX(x + 0.5f, y - 0.5f, z - 0.5f, u1,v1, b+c+f);
				}
			}
		}
	}
	const size_t solidCount = opaque.size();
    opaque.insert(opaque.end(), water.begin(), water.end());
    return opaque.empty() ? nullptr : new Mesh(opaque.data(), opaque.size(), quadIndices, solidCount);
}