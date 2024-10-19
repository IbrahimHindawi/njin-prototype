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

structdef(AnimScene) {
    AnimBone *rootnode;
    AnimClips animations;
};

