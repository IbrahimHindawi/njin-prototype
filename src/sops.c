#include "sops.h"

#include <glad/gl.h>
#include <bstrlib.h>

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

void meshProcess(Mesh *mesh, struct aiMesh *aimesh, const struct aiScene *scene) {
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
        meshProcess(&mesh, aimesh, scene);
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
void vertexSkinSetBoneDataToDefault(VertexSkin vertex) {
    for (i32 i = 0; i < max_bone_influence; i++) {
        vertex.boneids[i] = -1;
        vertex.weights[i] = 0.f;
    }
}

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

void meshSkinProcess(MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene) {
    for (u32 i = 0; i < aimesh->mNumVertices; i++) {
        VertexSkin vertex = {
            // might have to use AssimpGLMHelpers here...
            .pos = { aimesh->mVertices[i].x, aimesh->mVertices[i].y, aimesh->mVertices[i].z },
            .nor = { aimesh->mNormals[i].x, aimesh->mNormals[i].y, aimesh->mNormals[i].z },
            .tex = { aimesh->mTextureCoords[0][i].x, aimesh->mTextureCoords[0][i].y, 0.f },
        };
        vertexSkinSetBoneDataToDefault(vertex);
        hkArray_VertexSkin_append(&mesh->vertices, vertex);
    }
    for (u32 i = 0; i < aimesh->mNumFaces; i++) {
        struct aiFace aiface = aimesh->mFaces[i];
        for (u32 j = 0; j < aiface.mNumIndices; j++) {
            hkArray_u32_append(&mesh->indices, aiface.mIndices[j]);
        }
    }
    extractBoneWeights(mesh, aimesh, scene);
}

void extractBoneWeights(MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene) {
    for (i32 bonecount = 0; bonecount < aimesh->mNumBones; bonecount++) {
        i32 boneid = -1;
        const char *bonename = aimesh->mBones[bonecount]->mName.data;
        if (!hkHashMap_BoneInfo_get(&mesh->boneinfomap, bonename)) {
            BoneInfo boneinfo;
            boneinfo.id = mesh->bonecounter;
            // might have to use AssimpGLMHelpers here...
            struct aiMatrix4x4 aimatrix = aimesh->mBones[bonecount]->mOffsetMatrix;
            boneinfo.offset = (mat4s) {
                .m00 = aimatrix.a1, .m01 = aimatrix.a2, .m02 = aimatrix.a3, .m03 = aimatrix.a4,
                .m10 = aimatrix.b1, .m11 = aimatrix.b2, .m12 = aimatrix.b3, .m13 = aimatrix.b4,
                .m20 = aimatrix.c1, .m21 = aimatrix.c2, .m22 = aimatrix.c3, .m23 = aimatrix.c4,
                .m30 = aimatrix.d1, .m31 = aimatrix.d2, .m32 = aimatrix.d3, .m33 = aimatrix.d4,
            };
            hkHashMap_BoneInfo_set(&mesh->boneinfomap, bonename, boneinfo);
            boneid = mesh->bonecounter;
            mesh->bonecounter += 1;
        } else {
            BoneInfo *boneinfo = hkHashMap_BoneInfo_get(&mesh->boneinfomap, bonename);
            boneid = boneinfo->id;
        }
        assert(boneid != -1);
        // weights...
        struct aiVertexWeight *weights = aimesh->mBones[bonecount]->mWeights;
        int numweights = aimesh->mBones[bonecount]->mNumWeights;
        for (i32 weightcount = 0; weightcount < numweights; weightcount++) {
            i32 vertexid = weights[weightcount].mVertexId;
            f32 weight = weights[weightcount].mWeight;
            assert(vertexid <= mesh->vertices.length);
            vertexSkinSetBoneData(&mesh->vertices.data[vertexid], boneid, weight);
        }
    }
}

void vertexSkinSetBoneData(VertexSkin *vertex, i32 boneid, f32 weight) {
    for (i32 i = 0; i < max_bone_influence; i++) {
        if (vertex->boneids[i] < 0) {
            vertex->boneids[i] = boneid;
            vertex->weights[i] = weight;
            break;
        }
    }
}

void modelSkinLoad(ModelSkin *model, char *path) {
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
    modelSkinProcessNode(model, scene->mRootNode, scene);
}

void modelSkinProcessNode(ModelSkin *model, struct aiNode *node, const struct aiScene *scene) {
    for (u32 i = 0; i < node->mNumMeshes; i++) {
        struct aiMesh *aimesh = scene->mMeshes[node->mMeshes[i]];
        MeshSkin mesh = {0};
        meshSkinProcess(&mesh, aimesh, scene);
        hkArray_MeshSkin_append(&model->meshes, mesh);
    }
    for (u32 i = 0; i < node->mNumChildren; i++) {
        modelSkinProcessNode(model, node->mChildren[i], scene);
    }
}
