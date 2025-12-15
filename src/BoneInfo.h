#pragma once
#include <core.h>
#include <cglm/struct.h>

typedef struct sops_bone_info sops_bone_info;
struct sops_bone_info {
    mat4s offset;
    i32 id;
};
