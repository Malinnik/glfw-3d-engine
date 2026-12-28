#version 330 core
in vec3 illumination;
in vec2 a_texCoord;
out vec4 f_color;
uniform sampler2D u_texture0;

void main() {
    vec4 texel = texture(u_texture0,a_texCoord);
    vec3 linearColor = pow(texel.rgb,vec3(2.2))*illumination;
    f_color = vec4(pow(linearColor,vec3(1./2.2)),texel.a);
}
