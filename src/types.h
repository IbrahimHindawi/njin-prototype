//--------------------------------------------------------------------------------------------------- 
// this needs to be automated somehow for the sake of free gen'd data composition:
//
// struct T { ... };
// struct hkArray_T { T *data; ... }; OR #include <hkArray_T.h>
//
// struct S { hkArray_T t; ... };
//
// seems like it will be order dependent, check out nikki's code gen and
// maybe compile into separate .c files...
//--------------------------------------------------------------------------------------------------- 
#pragma once
#include <cglm/struct.h>
#include <hkArray_vec3s.h>
#include <hkArray_versors.h>
#include <hkArray_f32.h>
#include <hkArray_i8.h>
#include <hkArray_u32.h>
#include <hkArray_i32.h>
#include <hkArray_mat4s.h>

structdef(VertexWeight) {
    u32 vertexid;
    f32 weight;
};
#include <hkArray_VertexWeight.h>

structdef(Bone) {
    char *name;
    mat4s offset;
    hkArray_VertexWeight weights;
};
#include <hkArray_Bone.h>

structdef(AnimClipData) {
    const char *name;
    hkArray_vec3s positions;
    hkArray_versors rotations;
    hkArray_vec3s scales;
};
#include <hkArray_AnimClipData.h>

structdef(AnimClips) {
    f64 duration;
    f64 ticksperseconds;
    hkArray_AnimClipData channels;
};

structdef(SkeletalMesh) {
    hkArray_Bone bones;
    hkArray_vec3s vertices;
};

structdef(AnimBone) {
    const char *name;
    mat4s transformation;
    AnimBone *parent;
    AnimBone *children;
};

structdef(AnimScene) {
    AnimBone *rootnode;
    // AnimClips animations;
    AnimClips *animations;
    SkeletalMesh meshbonedata;
};

//---------------------------------------------------------------------------------------------------
// mesh
//---------------------------------------------------------------------------------------------------
structdef(Vertex) {
    vec3s pos;
    vec3s nor;
    vec3s tex;
};
#include <hkArray_Vertex.h>

structdef(Texture) {
    u32 id;
    char *type;
};
#include <hkArray_Texture.h>

structdef(Mesh) {
    hkArray_Vertex vertices;
    hkArray_u32 indices;
    hkArray_Texture textures;
    u32 vao;
    u32 vbo;
    u32 ebo;
};
#include <hkArray_Mesh.h>

structdef(Model) {
    hkArray_Mesh meshes;
    char *directory;
};
