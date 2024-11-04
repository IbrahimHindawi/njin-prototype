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
#define max_bone_influence 4
structdef(VertexSkin) {
    vec3s pos;
    vec3s nor;
    vec3s tex;
    vec3s tan;
    vec3s bitan;
    i32 boneids[max_bone_influence];
    f32 weights[max_bone_influence];
};
#include <hkArray_VertexSkin.h>
void vertexSkinSetBoneDataToDefault(VertexSkin vertex);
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
void extractBoneWeights(MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene);
void meshSkinProcess(MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene);

structdef(ModelSkin) {
    hkArray_MeshSkin meshes;
    char *directory;
};
void modelSkinLoad(ModelSkin *model, char *path);
void modelSkinProcessNode(ModelSkin *model, struct aiNode *node, const struct aiScene *scene);
