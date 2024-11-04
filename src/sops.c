#include "sops.h"

#include <glad/gl.h>
#include <bstrlib.h>

//---------------------------------------------------------------------------------------------------
// sops
//---------------------------------------------------------------------------------------------------
#include "models/circle.h"
#include "models/box.h"
#include "models/wall.h"
#include "models/pig.h"
#include "models/crag.h"
#include "models/column.h"
#include "models/ground.h"
#include "models/square.h"
#include "models/angel.h"

void MeshVAOGen(MeshData *mesh_data) {
    u32 vbo = 0;
    u32 ebo = 0;

    glGenVertexArrays(1, &mesh_data->vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(mesh_data->vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh_data->vertices_count * sizeof(f32), mesh_data->vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh_data->indices_count * sizeof(i32), mesh_data->indices, GL_STATIC_DRAW);

    // pos
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(f32), (void*)0);
    glEnableVertexAttribArray(0);  

    // tex
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(f32), (void*)(sizeof(f32) * 3));
    glEnableVertexAttribArray(1);  

    // nor
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(f32), (void*)(sizeof(f32) * 6));
    glEnableVertexAttribArray(2);  
    return;
}

MeshData MeshDataInitialize_(f32 *vertices, u32 vertices_count, u32 *indices, u32 indices_count) {
    MeshData result = {0};
    result.vertices = vertices;
    result.vertices_count = vertices_count;
    result.indices = indices;
    result.indices_count = indices_count;
    MeshVAOGen(&result);
    return result;
}

//---------------------------------------------------------------------------------------------------
// assimpmodel
//---------------------------------------------------------------------------------------------------
void meshSetupRender(Mesh *mesh) {
    glGenVertexArrays(1, &mesh->vao);
    glGenBuffers(1, &mesh->vbo);
    glGenBuffers(1, &mesh->ebo);

    glBindVertexArray(mesh->vao);

    glBindBuffer(GL_ARRAY_BUFFER, mesh->vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh->vertices.length * sizeof(Vertex), mesh->vertices.data, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh->ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh->indices.length * sizeof(u32), mesh->indices.data, GL_STATIC_DRAW);

    // pos
    glEnableVertexAttribArray(0);  
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);

    // tex
    glEnableVertexAttribArray(1);  
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(offsetof(Vertex, tex)));

    // nor
    glEnableVertexAttribArray(2);  
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(offsetof(Vertex, nor)));

    glBindVertexArray(0);
    return;
}

void processMesh(Mesh *mesh, struct aiMesh *aimesh, const struct aiScene *scene) {
    for (u32 i = 0; i < aimesh->mNumVertices; i++) {
        Vertex vertex = {
            .pos = { aimesh->mVertices[i].x, aimesh->mVertices[i].y, aimesh->mVertices[i].z },
            .nor = { aimesh->mNormals[i].x, aimesh->mNormals[i].y, aimesh->mNormals[i].z },
            .tex = { aimesh->mTextureCoords[0][i].x, aimesh->mTextureCoords[0][i].y, 0.f },
        };
        hkArray_Vertex_append(&mesh->vertices, vertex);
    }
    for (u32 i = 0; i < aimesh->mNumFaces; i++) {
        struct aiFace aiface = aimesh->mFaces[i];
        for (u32 j = 0; j < aiface.mNumIndices; j++) {
            hkArray_u32_append(&mesh->indices, aiface.mIndices[j]);
        }
    }
}

void modelProcessNode(Model *model, struct aiNode *node, const struct aiScene *scene) {
    for (u32 i = 0; i < node->mNumMeshes; i++) {
        struct aiMesh *aimesh = scene->mMeshes[node->mMeshes[i]];
        Mesh mesh = {0};
        processMesh(&mesh, aimesh, scene);
        hkArray_Mesh_append(&model->meshes, mesh);
    }
    for (u32 i = 0; i < node->mNumChildren; i++) {
        modelProcessNode(model, node->mChildren[i], scene);
    }
}

void modelLoad(Model *model, char *path) {
    const struct aiScene *scene = aiImportFile(path, aiProcess_Triangulate);
    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        printf("njin::assimp::error::%s\n", aiGetErrorString());
        return;
    }
    bstring result = cstr2bstr("C:/devel/njin/");
    int pathlastslashpos = binstrr(cstr2bstr(path), cstr2bstr(path)->slen, cstr2bstr("/"));
    bconcat(result, bmidstr(cstr2bstr(path), 0, pathlastslashpos));
    model->directory = bstr2cstr(result, '\0');
    printf("njin::assimp::model->directory::'%s'\n", model->directory);
    bdestroy(result);
    modelProcessNode(model, scene->mRootNode, scene);
}

//---------------------------------------------------------------------------------------------------
// assimp skin model
//---------------------------------------------------------------------------------------------------
void meshSkinSetupRender(MeshSkin *mesh) {
    glGenVertexArrays(1, &mesh->vao);
    glGenBuffers(1, &mesh->vbo);
    glGenBuffers(1, &mesh->ebo);

    glBindVertexArray(mesh->vao);

    glBindBuffer(GL_ARRAY_BUFFER, mesh->vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh->vertices.length * sizeof(VertexSkin), mesh->vertices.data, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh->ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh->indices.length * sizeof(u32), mesh->indices.data, GL_STATIC_DRAW);

    // pos
    glEnableVertexAttribArray(0);  
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(VertexSkin), (void*)0);

    // tex
    glEnableVertexAttribArray(1);  
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(VertexSkin), (void*)(offsetof(VertexSkin, tex)));

    // nor
    glEnableVertexAttribArray(2);  
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(VertexSkin), (void*)(offsetof(VertexSkin, nor)));

    // boneids
    glEnableVertexAttribArray(3);  
    glVertexAttribIPointer(3, 4, GL_INT, sizeof(VertexSkin), (void*)(offsetof(VertexSkin, boneids)));

    // nor
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(VertexSkin), (void*)(offsetof(VertexSkin, weights)));

    glBindVertexArray(0);
    return;
}
