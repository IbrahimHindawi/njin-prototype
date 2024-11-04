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

structdef(Model) {
    hkArray_Mesh meshes;
    char *directory;
};

void meshSetupRender(Mesh *mesh);
void processMesh(Mesh *mesh, struct aiMesh *aimesh, const struct aiScene *scene);
void modelProcessNode(Model *model, struct aiNode *node, const struct aiScene *scene);
void modelLoad(Model *model, char *path);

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

structdef(MeshSkin) {
    hkArray_VertexSkin vertices;
    hkArray_u32 indices;
    hkArray_Texture textures;
    u32 vao;
    u32 vbo;
    u32 ebo;
};
#include <hkArray_MeshSkin.h>

structdef(BoneInfo) {
    i32 id;
    mat4s offset;
};
#include <hkHashMap_BoneInfo.h>

structdef(ModelSkin) {
    hkHashMap_BoneInfo boneinfomap;
    i32 bonecounter;
    hkArray_MeshSkin meshes;
    char *directory;
};

void meshSkinSetupRender(MeshSkin *mesh);
