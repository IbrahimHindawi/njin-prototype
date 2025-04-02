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

typedef struct MeshData MeshData;
struct MeshData {
    f32 *vertices;
    u32 vertices_count;
    u32 *indices;
    u32 indices_count;
    u32 vao;
};

// h2o
void MeshVAOGen(MeshData *mesh_data);
#define MeshDataInitialize(meshname) MeshDataInitialize_(meshname##_vertices, sizeofarray(meshname##_vertices), meshname##_indices, sizeofarray(meshname##_indices))
MeshData MeshDataInitialize_(f32 *vertices, u32 vertices_count, u32 *indices, u32 indices_count);

//---------------------------------------------------------------------------------------------------
// assimp model
//---------------------------------------------------------------------------------------------------
typedef struct Vertex Vertex;
struct Vertex {
    vec3s pos;
    vec3s nor;
    vec3s tex;
};

typedef struct Texture Texture;
struct Texture {
    u32 id;
    char *type;
};

typedef struct Mesh Mesh;
struct Mesh {
    Array_Vertex vertices;
    Array_u32 indices;
    Array_Texture textures;
    u32 vao;
    u32 vbo;
    u32 ebo;
};
void meshSetupRender(Mesh *mesh);
void meshProcess(Arena *arena, Mesh *mesh, struct aiMesh *aimesh, const struct aiScene *scene);

typedef struct Model Model;
struct Model {
    Array_Mesh meshes;
    char *directory;
};
void modelLoad(Arena *arena, Model *model, char *path);
void modelProcessNode(Arena *arena, Model *model, struct aiNode *node, const struct aiScene *scene);

//---------------------------------------------------------------------------------------------------
// assimp skin model
//---------------------------------------------------------------------------------------------------
#define max_bones 100
#define max_bone_influence 4
typedef struct VertexSkin VertexSkin;
struct VertexSkin {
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

typedef struct MeshSkin MeshSkin;
struct MeshSkin {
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
void meshSkinExtractIdAndWeight(Arena *arena, MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene);
void meshSkinProcess(Arena *arena, MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene);

typedef struct ModelSkin ModelSkin;
struct ModelSkin {
    Array_MeshSkin meshes;
    char *directory;
};
void modelSkinLoad(Arena *arena, ModelSkin *model, char *path);
void modelSkinProcessNode(Arena *arena, ModelSkin *model, struct aiNode *node, const struct aiScene *scene);

//---------------------------------------------------------------------------------------------------
// bone
//---------------------------------------------------------------------------------------------------
typedef struct KeyPosition KeyPosition;
struct KeyPosition {
    vec3s position;
    f32 timestamp;
};

typedef struct KeyRotation KeyRotation;
struct KeyRotation {
    versors orient;
    f32 timestamp;
};

typedef struct KeyScale KeyScale;
struct KeyScale {
    vec3s scale;
    f32 timestamp;
};

typedef struct Bone Bone;
struct Bone {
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
Bone boneInitialize(Arena *arena, const char *name, i32 id, const struct aiNodeAnim *channel);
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
typedef struct Animation Animation;
struct Animation {
    Array_Bone bones;
    AssimpNodeData rootnode;
    Map_BoneInfo boneinfomap;
    f32 duration;
    i32 tickspersecond;
};
Animation animationInitialize(Arena *arena, ModelSkin *model, char const *animationpath);
Bone *animationFindBone(Animation *animation, char const *name);
void animationReadMissingBones(Arena *arena, Animation *animation, struct aiAnimation aianim, ModelSkin *model);
void animationReadHierarchyData(Arena *arena, Animation *animation, AssimpNodeData *dest, const struct aiNode *src);

typedef struct Animator Animator;
struct Animator {
    Array_mat4s finalbonematrices;
    Animation *currentanimation;
    f32 currentanimationtime;
    f32 deltatime;
};
Animator animatorInitialize(Arena *arena, Animation *animation);
void animatorUpdateAnimation(Arena *arena, Animator *animator, MeshSkin *mesh, f32 deltatime);
void animatorPlayAnimation(Animator *animator, Animation *animation);
// void animatorCalculateBoneTransform(Arena *arena, Animator *animator, const AssimpNodeData *node, mat4s parenttransform);
void animatorCalculateBoneTransform(Arena *arena, Animator *animator, MeshSkin *mesh, const AssimpNodeData *node, mat4s parenttransform);

//---------------------------------------------------------------------------------------------------
// resource ids
//---------------------------------------------------------------------------------------------------
enum ResourceMeshId {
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
MeshData MeshDataArray[resource_mesh_count];

enum ResourceMeshSkinId {
    resource_meshskin_g,
    resource_meshskin_d,
    resource_meshskin_count,
};
ModelSkin ModelSkinDataArray[resource_meshskin_count];

enum ResourceAnimId {
    resource_anim_idle,
    resource_anim_run,
    resource_anim_punch,
    resource_anim_shout,
    resource_anim_magic,
    resource_anim_dash,
    resource_anim_count,
};
Animation AnimationDataArray[resource_anim_count];

f32 animationGetFrames(Animation *animation) { return animation->duration / animation->tickspersecond; }
