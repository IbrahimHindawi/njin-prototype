#version 430 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aCoord;
layout(location = 2) in vec3 aNormal;

out vec3 Coord;
out vec3 FragPosWS;   // world-space position (for your existing lighting)
out vec3 NormalWS;    // world-space normal (for your existing lighting)
out vec3 NormalVS;    // view-space normal (for outline buffer)

#include "mvp.uniform.glsl"

void main() {
    // Positions
    vec4 worldPos = uniform_mvp.model * vec4(aPos, 1.0);
    FragPosWS = worldPos.xyz;
    gl_Position = uniform_mvp.proj * uniform_mvp.view * worldPos;

    // UVs
    Coord = aCoord;

    // Normals
    // World-space normal for your current lighting:
    NormalWS = normalize(mat3(transpose(inverse(uniform_mvp.model))) * aNormal);

    // View-space normal for the normal MRT (more stable for screen-space edges):
    NormalVS = normalize(mat3(transpose(inverse(uniform_mvp.view * uniform_mvp.model))) * aNormal);
}
