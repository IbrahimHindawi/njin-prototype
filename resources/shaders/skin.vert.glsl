#version 430 core

layout(location = 0) in vec3 pos;       // position in bind pose
layout(location = 1) in vec3 nor;       // normal in bind pose
layout(location = 2) in vec3 tex;       // uv/coord (vec3 in your pipeline)
layout(location = 5) in ivec4 boneIds; 
layout(location = 6) in vec4  weights;

#include "mvp.uniform.glsl"
#include "bones.uniform.glsl"

const int max_bones = 100;
const int max_bone_influence = 4;
uniform mat4 finalBonesMatrices[max_bones];

out vec3 Coord;       // passthrough (use .xy in FS)
out vec3 FragPosWS;   // world-space position
out vec3 NormalWS;    // world-space normal (for lighting)
out vec3 NormalVS;    // view-space normal (for MRT/edge pass)

void main() {
    // --- Skinning in object space ---
    vec4 skinnedPos   = vec4(0.0);
    vec3 skinnedNorm  = vec3(0.0);

    // (Optional) ensure weights sum ~1.0; skipping normalization for speed if authoring is clean
    for (int i = 0; i < max_bone_influence; ++i) {
        int  id = boneIds[i];
        float w = weights[i];
        if (id < 0 || id >= max_bones || w <= 0.0) continue;

        // mat4 B = finalBonesMatrices[id];
        mat4 B = uniform_bones.bones[id];
        skinnedPos  += (B * vec4(pos, 1.0)) * w;

        // Use upper-left 3x3 for normals (bone matrices typically rigid)
        skinnedNorm += mat3(B) * nor * w;
    }

    // Fallback: if no valid weights, use bind pose
    if (skinnedPos == vec4(0.0))  skinnedPos = vec4(pos, 1.0);
    if (length(skinnedNorm) == 0.0) skinnedNorm = nor;

    // --- Transform to world & view spaces ---
    vec4 worldPos = uniform_mvp.model * skinnedPos;

    // Correct normal for non-uniform model scale: inverse-transpose(model)
    mat3 nModel = mat3(transpose(inverse(uniform_mvp.model)));
    vec3 nWS    = normalize(nModel * skinnedNorm);

    // View-space normal for stable screen-space edges
    mat3 nView  = mat3(transpose(inverse(uniform_mvp.view * uniform_mvp.model)));
    vec3 nVS    = normalize(nView * skinnedNorm);

    // --- Outputs ---
    Coord     = tex;
    FragPosWS = worldPos.xyz;
    NormalWS  = nWS;
    NormalVS  = nVS;

    gl_Position = uniform_mvp.proj * uniform_mvp.view * worldPos;
}
