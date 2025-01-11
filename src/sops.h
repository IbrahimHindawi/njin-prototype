#pragma once
#include <core.h>

#include <cglm/struct.h>

#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include "AssimpNodeData.h"
#include "BoneInfo.h"
#include <Array.h>
#include <Map.h>

//---------------------------------------------------------------------------------------------------
// sops
//---------------------------------------------------------------------------------------------------
#include "core.h"
#include "models/circle.h"
#include "models/box.h"
#include "models/wall.h"
#include "models/pig.h"
#include "models/crag.h"
#include "models/column.h"
#include "models/ground.h"
#include "models/square.h"
#include "models/angel.h"
#include "models/sprite.h"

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
    resource_mesh_sprite,
    resource_mesh_triangle,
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

structdef(Texture) {
    u32 id;
    char *type;
};

structdef(Mesh) {
    Array_Vertex vertices;
    Array_u32 indices;
    Array_Texture textures;
    u32 vao;
    u32 vbo;
    u32 ebo;
};
void meshSetupRender(Mesh *mesh);
void meshProcess(Mesh *mesh, struct aiMesh *aimesh, const struct aiScene *scene);

structdef(Model) {
    Array_Mesh meshes;
    char *directory;
};
void modelLoad(Model *model, char *path);
void modelProcessNode(Model *model, struct aiNode *node, const struct aiScene *scene);

//---------------------------------------------------------------------------------------------------
// assimp skin model
//---------------------------------------------------------------------------------------------------
#define max_bones 200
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
void vertexSkinSetBoneDataToDefault(VertexSkin *vertex);
void vertexSkinSetBoneData(VertexSkin *vertex, i32 boneid, f32 weight);

// #include "BoneInfo.h"

structdef(MeshSkin) {
    Array_VertexSkin vertices;
    Array_u32 indices;
    Array_Texture textures;
    Map_BoneInfo boneinfomap;
    i32 bonecounter;
    u32 vao;
    u32 vbo;
    u32 ebo;
};
void meshSkinSetupRender(MeshSkin *mesh);
void meshSkinExtractIdAndWeight(MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene);
void meshSkinProcess(MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene);

structdef(ModelSkin) {
    Array_MeshSkin meshes;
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

structdef(KeyRotation) {
    versors orient;
    f32 timestamp;
};

structdef(KeyScale) {
    vec3s scale;
    f32 timestamp;
};

structdef(Bone) {
    Array_KeyPosition positions;
    i32 npositions;
    Array_KeyRotation rotations;
    i32 nrotations;
    Array_KeyScale scales;
    i32 nscales;
    mat4s localtransform;
    char const *name;
    i32 id;
};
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
// codegen issue: seperate h & c

structdef(Animation) {
    Array_Bone bones;
    AssimpNodeData rootnode;
    Map_BoneInfo boneinfomap;
    f32 duration;
    i32 tickspersecond;
};
Animation animationInitialize(char *animationpath, ModelSkin *model);
Bone *animationFindBone(Animation *animation, const char *name);
void animationReadMissingBones(Animation *animation, struct aiAnimation aianim, ModelSkin *model);
void animationReadHierarchyData(Animation *animation, AssimpNodeData *dest, const struct aiNode *src);

structdef(Animator) {
    Array_mat4s finalbonematrices;
    Animation *currentanimation;
    f32 currentanimationtime;
    f32 deltatime;
};
Animator animatorInitialize(Animation *animation);
void animatorUpdateAnimation(Animator *animator, f32 deltatime);
void animatorPlayAnimation(Animator *animator, Animation *animation);
void animatorCalculateBoneTransform(Animator *animator, const AssimpNodeData *node, mat4s parenttransform);
