#pragma once

#include <string>

#include <glad/glad.h>
#include <glm/glm.hpp>

class Shader {
public:
    // Shader(const std::string& vertexShaderSource, const std::string& fragmentShaderSource);
    Shader();
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    ~Shader();

    void use();
    void uniformFloat(const char* name, float v) { glUniform1f(glGetUniformLocation(ID,name),v); }
    void uniformVec3(const char* name, glm::vec3 v) { glUniform3f(glGetUniformLocation(ID,name),v.x,v.y,v.z); }
    void uniformMatrix(std::string name, glm::mat4 matrix);
    void uniformInt(const std::string& name, int value);

private:
    GLuint ID;
    void compileShader(const std::string& vertexShaderSource, const std::string& fragmentShaderSource);
};
