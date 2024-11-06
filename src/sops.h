#pragma once
#include <core.h>

#include "types.h"

#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

enum MeshName {
    resource_mesh_circle,
    resource_mesh_box,
    resource_mesh_square,
    resource_mesh_wall,
    resource_mesh_pig,
    resource_mesh_crag,
    resource_mesh_column,
    resource_mesh_ground,
    resource_mesh_angel,
    resource_mesh_squab,
    resource_mesh_count
};

structdef(MeshData) {
    f32 *vertices;
    u32 vertices_count;
    u32 *indices;
    u32 indices_count;
    u32 vao;
};
MeshData MeshDataArray[resource_mesh_count];

// h2o
void MeshVAOGen(MeshData *mesh_data);
#define MeshDataInitialize(meshname) MeshDataInitialize_(meshname##_vertices, sizeofarray(meshname##_vertices), meshname##_indices, sizeofarray(meshname##_indices))
MeshData MeshDataInitialize_(f32 *vertices, u32 vertices_count, u32 *indices, u32 indices_count);

//---------------------------------------------------------------------------------------------------
// assimp model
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
void meshSetupRender(Mesh *mesh);
void meshProcess(Mesh *mesh, struct aiMesh *aimesh, const struct aiScene *scene);

structdef(Model) {
    hkArray_Mesh meshes;
    char *directory;
};

void modelLoad(Model *model, char *path);
void modelProcessNode(Model *model, struct aiNode *node, const struct aiScene *scene);

//---------------------------------------------------------------------------------------------------
// assimp skin model
//---------------------------------------------------------------------------------------------------
#define max_bones 100
#define max_bone_influence 4
structdef(VertexSkin) {
    vec3s pos;
    vec3s nor;
    vec3s tex;
    // vec3s tan;
    // vec3s bitan;
    i32 boneids[max_bone_influence];
    f32 weights[max_bone_influence];
};
#include <hkArray_VertexSkin.h>
void vertexSkinSetBoneDataToDefault(VertexSkin *vertex);
void vertexSkinSetBoneData(VertexSkin *vertex, i32 boneid, f32 weight);

structdef(BoneInfo) {
    mat4s offset;
    i32 id;
};
#include <hkHashMap_BoneInfo.h>

structdef(MeshSkin) {
    hkArray_VertexSkin vertices;
    hkArray_u32 indices;
    hkArray_Texture textures;
    hkHashMap_BoneInfo boneinfomap;
    i32 bonecounter;
    u32 vao;
    u32 vbo;
    u32 ebo;
};
#include <hkArray_MeshSkin.h>
void meshSkinSetupRender(MeshSkin *mesh);
void meshSkinExtractIdAndWeight(MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene);
void meshSkinProcess(MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene);

structdef(ModelSkin) {
    hkArray_MeshSkin meshes;
    char *directory;
};
void modelSkinLoad(ModelSkin *model, char *path);
void modelSkinProcessNode(ModelSkin *model, struct aiNode *node, const struct aiScene *scene);

//---------------------------------------------------------------------------------------------------
// bone
//---------------------------------------------------------------------------------------------------
structdef(KeyPosition) {
    vec3s position;
    f32 timestamp;
};
#include <hkArray_KeyPosition.h>

structdef(KeyRotation) {
    versors orient;
    f32 timestamp;
};
#include <hkArray_KeyRotation.h>

structdef(KeyScale) {
    vec3s scale;
    f32 timestamp;
};
#include <hkArray_KeyScale.h>

structdef(Bone) {
    hkArray_KeyPosition positions;
    i32 npositions;
    hkArray_KeyRotation rotations;
    i32 nrotations;
    hkArray_KeyScale scales;
    i32 nscales;
    mat4s localtransform;
    char *name;
    i32 id;
};
#include <hkArray_Bone.h>
Bone boneInitialize(const char *name, i32 id, const struct aiNodeAnim *channel);
void boneUpdate(Bone *bone, f32 animationtime);
i32 boneGetPositionIndex(Bone *bone, f32 animationtime);
i32 boneGetRotationIndex(Bone *bone, f32 animationtime);
i32 boneGetScaleIndex(Bone *bone, f32 animationtime);
i32 boneGetScaleFactor(Bone *bone, f32 lasttimestep, f32 nexttimestep, f32 animationtime);
mat4s boneInterpolatePosition(Bone *bone, f32 animationtime);
mat4s boneInterpolateRotation(Bone *bone, f32 animationtime);
mat4s boneInterpolateScale(Bone *bone, f32 animationtime);

//---------------------------------------------------------------------------------------------------
// animation
//---------------------------------------------------------------------------------------------------
// #include <hkArray_AssimpNodeData.h>
// codegen issue: seperate h & c
structdecl(AssimpNodeData);

structdef(hkArray_AssimpNodeData) {
    AssimpNodeData *data;
    size_t length;
    size_t border;
};

hkArray_AssimpNodeData hkArray_AssimpNodeData_create(size_t length);
void hkArray_AssimpNodeData_destroy(hkArray_AssimpNodeData *array);
AssimpNodeData *hkArray_AssimpNodeData_resize(hkArray_AssimpNodeData *array, size_t new_border);
AssimpNodeData *hkArray_AssimpNodeData_append(hkArray_AssimpNodeData *array, AssimpNodeData elem);
int hkArray_AssimpNodeData_is_empty(hkArray_AssimpNodeData *array);

structdef(AssimpNodeData) {
    mat4s transformation;
    char *name;
    i32 childrencount;
    hkArray_AssimpNodeData children;
};
// #include <hkArray_AssimpNodeData.h>
hkArray_AssimpNodeData hkArray_AssimpNodeData_create(size_t length) {
    hkArray_AssimpNodeData array = {0};
    if (length == 0) {
        array.length = 0;
        array.border = 0;
        array.data = NULL;
        return array;
    }
    array.length = length;
    array.data = malloc(sizeof(AssimpNodeData) * length);
    if (array.data == NULL) {
        printf("Memory Allocation Failure!");
        exit(-1);
    }
    // #ifdef DEBUG
    memset(array.data, 0, sizeof(AssimpNodeData) * length);
    // #endif
    array.border = length;
    return array;
}

void hkArray_AssimpNodeData_destroy(hkArray_AssimpNodeData *array) {
    array->border = 0;
    array->length = 0;
    free(array->data);
}

AssimpNodeData *hkArray_AssimpNodeData_resize(hkArray_AssimpNodeData *array, size_t new_border) {
    size_t old_border = array->border;
    array->border *= 2;
    // array->border = new_border;
    new_border = array->border;
    array->data = realloc(array->data, sizeof(AssimpNodeData) * array->border);
    if (array->data == NULL) {
        printf("Memory Reallocation Failure!");
        exit(-1);
    }
    // #ifdef DEBUG
    if (new_border > old_border) {
        size_t border_difference = new_border - old_border;
        char *cursor = (char *)array->data;
        memset(cursor + (sizeof(AssimpNodeData) * old_border), 0, sizeof(AssimpNodeData) * border_difference);
    }
    // #endif
    array->border = new_border;
    return array->data;
}

AssimpNodeData *hkArray_AssimpNodeData_append(hkArray_AssimpNodeData *array, AssimpNodeData elem) {
    if (array->length == 0 && array->border == 0) { 
        array->length += 1;
        array->border += 1;
        // hkArray_AssimpNodeData_resize(array, array->border);
        array->data = realloc(NULL, sizeof(AssimpNodeData) * array->border);
        array->data[array->length - 1] = elem;
        // char *cursor = (char *)array->data;
        // memcpy(cursor, elem, array->unit_size);
        return array->data;
    }
    if (array->length == array->border ) {
        array->border *= 2;
        // TODO: check if it zeroes out properly
        hkArray_AssimpNodeData_resize(array, array->border);
    }
    array->length += 1;
    array->data[array->length - 1] = elem;
    // char *cursor = (char *)array->data;
    // memcpy(cursor + ((array->length - 1) * array->unit_size), elem, array->unit_size);
    return array->data;
}

int hkArray_AssimpNodeData_is_empty(hkArray_AssimpNodeData *array) {
    return array->length == 0 ? 1 : 0;
}

structdef(Animation) {
    f32 duration;
    i32 tickspersecond;
    hkArray_Bone bones;
    AssimpNodeData rootnode;
    hkHashMap_BoneInfo boneinfomap;
};

Animation animationInitialize(char *animationpath, ModelSkin *model);
Bone *animationFindBone(Animation *animation, const char *name);
void animationReadMissingBones(Animation *animation, struct aiAnimation aianim, ModelSkin *model);
void animationReadHierarchyData(Animation *animation, AssimpNodeData *dest, const struct aiNode *src);

structdef(Animator) {
    hkArray_mat4s finalbonematrices;
    Animation *currentanimation;
    f32 currenttime;
    f32 deltatime;
};

Animator animatorInitialize(Animation *animation);
void animatorUpdateAnimation(Animator *animator, f32 deltatime);
void animatorPlayAnimation(Animator *animator, Animation *animation);
void animatorCalculateBoneTransform(Animator *animator, const AssimpNodeData *node, mat4s parenttransform);
