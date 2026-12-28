#include <glad/glad.h>

#include "mesh.h"
#include "graphics/renderer/opengl/renderer.h"


Mesh::Mesh(const float *buffer, size_t vertices, const int *attrs) : vertices(vertices)
{
    vertexSize = 0;

    for (int i = 0; attrs[i]; i++)
    {
        vertexSize += attrs[i];
    }
    renderer::opengl::Mesh::create(buffer, vertices, attrs, vao, vbo, vertexSize);
}

// Four packed vertices per texel keep even worst-case chunks below the
// OpenGL 3.3 minimum texture-buffer limit of 65536 texels.
Mesh::Mesh(const unsigned int* packed, size_t count, unsigned indices, size_t solids)
    : vertices(count), vertexSize(1), opaqueVertices(solids)
{
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,indices);
    glBindVertexArray(0);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_TEXTURE_BUFFER, vbo);
    glBufferData(GL_TEXTURE_BUFFER, ((count + 3) / 4) * 16, packed, GL_STATIC_DRAW);
    glGenTextures(1, &vertexTexture);
    glBindTexture(GL_TEXTURE_BUFFER, vertexTexture);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGBA32UI, vbo);
    glBindTexture(GL_TEXTURE_BUFFER, 0);
    glBindBuffer(GL_TEXTURE_BUFFER, 0);
}

Mesh::~Mesh()
{
    if (vertexTexture) glDeleteTextures(1, &vertexTexture);
    renderer::opengl::Mesh::del(vao, vbo);
}

void Mesh::reload(const float *buffer, size_t vertices)
{
    renderer::opengl::Mesh::reload(buffer, vertices, vao, vbo, vertexSize);
    this->vertices = vertices;
}

void Mesh::draw(unsigned int primitive)
{
    if (vertexTexture) drawQuads(0, opaqueVertices);
    else renderer::opengl::Mesh::draw(primitive, vao, vertices);
}

void Mesh::drawQuads(size_t first, size_t count)
{
    if (!count) return;
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_BUFFER, vertexTexture);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao);
    const size_t offset = first/4*6*sizeof(unsigned);
    glDrawElements(GL_TRIANGLES, GLsizei(count/4*6), GL_UNSIGNED_INT,
                   reinterpret_cast<const void*>(offset));
    glBindVertexArray(0);
}