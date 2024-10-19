#pragma once
#include <core.h>
#include <cglm/struct.h>

structdecl(hkArray_AnimBone);
structdef(AnimBone) {
    const char *name;
    mat4s transformation;
    AnimBone *parent;
    hkArray_AnimBone *children;
};

structdecl(hkArray_AnimClipData);
structdef(AnimClips) {
    f64 duration;
    f64 ticksperseconds;
    hkArray_AnimClipData *channels;
};

structdecl(hkArray_vec3s);
structdecl(hkArray_versors);
structdef(AnimClipData) {
    const char *name;
    hkArray_vec3s *positions;
    hkArray_versors *rotations;
    hkArray_vec3s *scales;
};

structdef(VertexWeight) {
    u32 vertexid;
    f32 weight;
};

structdecl(hkArray_VertexWeight);
structdef(Bone) {
    char *name;
    hkArray_VertexWeight *weights;
    mat4s offset;
};

structdecl(hkArray_Bone);
structdef(SkeletalMesh) {
    hkArray_Bone *bones;
    hkArray_vec3s *vertices;
};

structdecl(hkArray_AnimClips);
structdecl(MeshRawData);
structdef(AnimScene) {
    AnimBone *rootnode;
    // AnimClips animations;
    hkArray_AnimClips *animations;
    SkeletalMesh meshbonedata;
};
