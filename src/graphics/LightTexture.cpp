#include <glad/glad.h>
#include "LightTexture.h"

LightTexture::~LightTexture() { reset(); }
void LightTexture::reset() {
    if (id) glDeleteTextures(1,&id);
    id = 0;
}

void LightTexture::bind(const LightVolume& data, bool dirty) {
    glActiveTexture(GL_TEXTURE2);
    if (!id) {
        glGenTextures(1,&id);
        glBindTexture(GL_TEXTURE_3D,id);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexImage3D(GL_TEXTURE_3D,0,GL_R16UI,18,18,18,0,GL_RED_INTEGER,GL_UNSIGNED_SHORT,data.data());
    } else {
        glBindTexture(GL_TEXTURE_3D,id);
        if (dirty) glTexSubImage3D(GL_TEXTURE_3D,0,0,0,0,18,18,18,GL_RED_INTEGER,GL_UNSIGNED_SHORT,data.data());
    }
    glActiveTexture(GL_TEXTURE0);
}
