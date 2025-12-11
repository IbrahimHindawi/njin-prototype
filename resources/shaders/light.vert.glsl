#version 430 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aCoord;
layout(location = 2) in vec3 aNormal;

out vec3 Coord;
out vec3 Normal;
out vec3 FragPos;

#include "mvp.uniform.glsl"

void main() {
    // gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.f);
    gl_Position = uniform_mvp.proj * uniform_mvp.view * uniform_mvp.model * vec4(aPos, 1.0f);
    FragPos = vec3(uniform_mvp.model * vec4(aPos, 1.0f));
    Coord = aCoord;
    // investigate
    // Normal = aNormal;
    Normal = mat3(transpose(inverse(uniform_mvp.model))) * aNormal;
}
