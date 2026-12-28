#version 330 core

uniform usamplerBuffer u_vertices;
uniform mat4 model;
uniform mat4 projview;
out vec4 a_color;
out vec2 a_texCoord;

void main()
{
    uint data = texelFetch(u_vertices, gl_VertexID / 4)[gl_VertexID % 4];
    vec3 position = vec3(data & 31u, (data >> 5) & 31u, (data >> 10) & 31u) - 0.5;
    a_texCoord = vec2((data >> 15) & 31u, (data >> 20) & 31u) / 16.0;
    float light = float(data >> 25) / 127.0;
    a_color = vec4(vec3(light), 1.0);
    gl_Position = projview * model * vec4(position, 1.0);
}
