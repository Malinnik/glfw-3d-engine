#version 330 core
in vec3 illumination;
in vec2 a_texCoord;
out vec4 f_color;
uniform sampler2D u_texture0;

void main() {
    vec4 texel = texture(u_texture0,a_texCoord);
    // pow(pow(texel,2.2)*light,1/2.2) with the texture powers cancelled.
    f_color = vec4(texel.rgb*pow(illumination,vec3(1./2.2)),texel.a);
}
