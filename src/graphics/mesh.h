#pragma once
#include <cstddef>

class Mesh{
    unsigned int vertexTexture = 0;
    unsigned int vao;
    unsigned int vbo;

    size_t vertices;
    size_t vertexSize;
    size_t opaqueVertices = 0;
    void drawQuads(size_t first, size_t count);

    public:
        Mesh(const float* buffer, size_t vertices, const int* attrs);
        Mesh(const unsigned int* packed, size_t count, unsigned indices, size_t solids);
        ~Mesh();

        void reload(const float* buffer, size_t vertices);
        void draw(unsigned int primitive);
        bool hasWater() const { return vertexTexture && opaqueVertices < vertices; }
        void drawWater() { drawQuads(opaqueVertices, vertices - opaqueVertices); }
};