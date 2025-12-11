layout(std140, binding = 1) uniform Bones {
    mat4 bones[100]; // MAX_BONES, must match C
} uniform_bones;
