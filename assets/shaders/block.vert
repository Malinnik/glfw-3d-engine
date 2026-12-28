#version 330 core
uniform usamplerBuffer u_vertices;
uniform usampler3D u_light;
uniform mat4 model;
uniform mat4 projview;
uniform vec3 u_sunColor = vec3(1);
uniform float u_sunBrightness = 1.0;
uniform int u_mode = 0;
uniform int u_disableAO = 0;
out vec3 illumination;
out vec2 a_texCoord;

const ivec3 normals[6] = ivec3[6](ivec3(0,1,0),ivec3(0,-1,0),ivec3(1,0,0),
                                 ivec3(-1,0,0),ivec3(0,0,1),ivec3(0,0,-1));
const float shade[6] = float[6](1.,.75,.95,.85,.9,.8);

vec4 sampleLight(ivec3 p) {
    uint v = texelFetch(u_light,p.xzy,0).r;
    return vec4((v>>8)&15u,(v>>4)&15u,v&15u,v>>12)/15.;
}

void main() {
    uint data = texelFetch(u_vertices,gl_VertexID/4)[gl_VertexID%4];
    ivec3 corner = ivec3(data&31u,(data>>5)&31u,(data>>10)&31u);
    a_texCoord = vec2((data>>15)&31u,(data>>20)&31u)/16.;
    int face = int((data>>25)&7u);
    ivec3 n = normals[face];
    ivec3 a = face<2 ? ivec3(1,0,0) : ivec3(0,1,0);
    ivec3 b = face<4 ? ivec3(0,0,1) : ivec3(1,0,0);
    int i = int((data>>30)&1u), j = int(data>>31);
    ivec3 p = corner + ivec3(1) - max(n,ivec3(0)) - i*a - j*b;
    vec3 emission = sampleLight(p).rgb;
    if (max(emission.r,max(emission.g,emission.b)) < 1.) emission = vec3(0);
    p += n;
    a *= 2*i-1;
    b *= 2*j-1;
    vec4 center = sampleLight(p), left = sampleLight(p+a), right = sampleLight(p+b);
    vec4 diagonal = sampleLight(p+a+b);
    // A diagonal cannot shine between two closed sides.
    diagonal *= sign(left+right);
    vec4 light = (center+left+right+diagonal)*.25;
    vec3 sky = light.a*u_sunColor*u_sunBrightness;
    vec3 color = max(sky,light.rgb);
    if (u_mode==1) { color = sky; emission = vec3(0); }
    if (u_mode==2) color = light.rgb;
    float ao = u_disableAO==1 ? 1. : 1.-.15*float((data>>28)&3u);
    illumination = u_mode==3 ? vec3(1) : max(emission,color*shade[face]*ao);
    gl_Position = projview*model*vec4(vec3(corner)-.5,1.);
}
