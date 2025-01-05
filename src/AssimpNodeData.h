#pragma once
#include <core.h>
#include <cglm/struct.h>
#include <Array_AssimpNodeData.h>

structdef(AssimpNodeData) {
    mat4s transformation;
    char const *name;
    i32 childrencount;
    Array_AssimpNodeData children;
};
