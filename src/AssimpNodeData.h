#pragma once
#include <core.h>
#include <cglm/struct.h>
#include <hkArray_AssimpNodeData.h>

structdef(AssimpNodeData) {
    mat4s transformation;
    char *name;
    i32 childrencount;
    hkArray_AssimpNodeData children;
};
