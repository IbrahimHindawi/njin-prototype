#include "sops.h"
#include "assimp/cimport.h"

#include <glad/glad.h>
#include <bstrlib.h>


//---------------------------------------------------------------------------------------------------
// convert
//---------------------------------------------------------------------------------------------------
vec3s ai2glm_vec3s(struct aiVector3D in) {
    return (vec3s) {
        .x = in.x,
        .y = in.y,
        .z = in.z,
    };
}

versors ai2glm_versors(struct aiQuaternion in) {
    return (versors) {
        .x = in.x,
        .y = in.y,
        .z = in.z,
        .w = in.w,
    };
}

mat4s ai2glm_mat4s(struct aiMatrix4x4 in) {
    return (mat4s) {
        .m00 = in.a1, .m10 = in.a2, .m20 = in.a3, .m30 = in.a4,
        .m01 = in.b1, .m11 = in.b2, .m21 = in.b3, .m31 = in.b4,
        .m02 = in.c1, .m12 = in.c2, .m22 = in.c3, .m32 = in.c4,
        .m03 = in.d1, .m13 = in.d2, .m23 = in.d3, .m33 = in.d4,
    };
}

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

    // int size_after = 0;
    // glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size_after);
    // printf("EBO after VAO creation = %d\n", size_after);

    glBindVertexArray(0);
    return;
}

void MeshVAOGenPos(MeshData *mesh_data) {
    u32 vbo = 0;
    u32 ebo = 0;

    glGenVertexArrays(1, &mesh_data->vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(mesh_data->vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    // glBufferData(GL_ARRAY_BUFFER, mesh_data->vertices_count * sizeof(f32), mesh_data->vertices, GL_STREAM_DRAW);
    glBufferData(GL_ARRAY_BUFFER, mesh_data->vertices_count * sizeof(f32), mesh_data->vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    // glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh_data->indices_count * sizeof(i32), mesh_data->indices, GL_STREAM_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh_data->indices_count * sizeof(i32), mesh_data->indices, GL_STATIC_DRAW);

    // pos
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(f32), (void*)0);
    glEnableVertexAttribArray(0);  

    return;
}

// MeshData MeshDataInitialize_(const f32 *vertices, u32 vertices_count, const u32 *indices, u32 indices_count) {
//     MeshData result = {0};
//     result.vertices = vertices;
//     result.vertices_count = vertices_count;
//     result.indices = indices;
//     result.indices_count = indices_count;
//     MeshVAOGen(&result);
//     return result;
// }

MeshData MeshDataInitialize(const char *path) {
    MeshData result = {0};

    const struct aiScene *scene = aiImportFile(
        path,
        aiProcess_Triangulate |
        aiProcess_GenNormals |
        aiProcess_JoinIdenticalVertices |
        aiProcess_CalcTangentSpace |
        aiProcess_ImproveCacheLocality
    );

    if (!scene || scene->mNumMeshes == 0) {
        printf("FBX load FAILED: %s\n", path);
        DebugBreak();
    }

    // printf("FBX Meshes in %s:\n", path);
    // for (int i = 0; i < scene->mNumMeshes; i++) {
    //     printf("  Mesh %d: vertices=%u faces=%u\n", i, scene->mMeshes[i]->mNumVertices, scene->mMeshes[i]->mNumFaces);
    // }

    const struct aiMesh *mesh = scene->mMeshes[0];
    bool has_uv  = (mesh->mTextureCoords[0] != NULL);
    bool has_norm = (mesh->mNormals != NULL);

    if (!has_uv) {
        printf("WARNING: Mesh %s has NO UVs! Setting UVs to 0.\n", path);
    }

    if (!has_norm) {
        printf("WARNING: Mesh %s has NO normals! Forcing (0,1,0).\n", path);
    }

    u32 vert_count = mesh->mNumVertices;
    u32 index_count = mesh->mNumFaces * 3;

    // pos(3) + uv(3) + normal(3) = 9 floats
    u32 floats_per_vertex = 9;

    f32 *verts = malloc(sizeof(f32) * vert_count * floats_per_vertex);
    u32 *inds  = malloc(sizeof(u32) * index_count);

    u32 v = 0;

    for (u32 i = 0; i < vert_count; i++) {

        // ---- POS ----
        verts[v++] = mesh->mVertices[i].x;
        verts[v++] = mesh->mVertices[i].y;
        verts[v++] = mesh->mVertices[i].z;

        // ---- UV (vec3) ----
        if (mesh->mTextureCoords[0]) {
            verts[v++] = mesh->mTextureCoords[0][i].x;
            verts[v++] = mesh->mTextureCoords[0][i].y;
            verts[v++] = 0.0f; // keep vec3 uv
        } else {
            verts[v++] = 0.0f;
            verts[v++] = 0.0f;
            verts[v++] = 0.0f;
        }

        // ---- NORMAL ----
        if (mesh->mNormals) {
            verts[v++] = mesh->mNormals[i].x;
            verts[v++] = mesh->mNormals[i].y;
            verts[v++] = mesh->mNormals[i].z;
        } else {
            verts[v++] = 0.0f;
            verts[v++] = 1.0f;
            verts[v++] = 0.0f;
        }
    }

    // ---- INDICES ----
    u32 ii = 0;
    for (u32 f = 0; f < mesh->mNumFaces; f++) {
        const struct aiFace *face = &mesh->mFaces[f];
        inds[ii++] = face->mIndices[0];
        inds[ii++] = face->mIndices[1];
        inds[ii++] = face->mIndices[2];
    }

    result.vertices = verts;
    result.vertices_count = vert_count * floats_per_vertex;
    result.indices = inds;
    result.indices_count = index_count;

    MeshVAOGen(&result);

    aiReleaseImport(scene);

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

void meshProcess(Arena *arena, Mesh *mesh, struct aiMesh *aimesh, const struct aiScene *scene) {
    for (u32 i = 0; i < aimesh->mNumVertices; i++) {
        Vertex vertex = {
            .pos = ai2glm_vec3s(aimesh->mVertices[i]),
            .nor = ai2glm_vec3s(aimesh->mNormals[i]),
            .tex = ai2glm_vec3s(aimesh->mTextureCoords[0][i]),
        };
        Array_Vertex_append(arena, &mesh->vertices, vertex);
    }
    for (u32 i = 0; i < aimesh->mNumFaces; i++) {
        struct aiFace aiface = aimesh->mFaces[i];
        for (u32 j = 0; j < aiface.mNumIndices; j++) {
            Array_u32_append(arena, &mesh->indices, aiface.mIndices[j]);
        }
    }
}

void modelProcessNode(Arena *arena, Model *model, struct aiNode *node, const struct aiScene *scene) {
    for (u32 i = 0; i < node->mNumMeshes; i++) {
        struct aiMesh *aimesh = scene->mMeshes[node->mMeshes[i]];
        Mesh mesh = {0};
        meshProcess(arena, &mesh, aimesh, scene);
        Array_Mesh_append(arena, &model->meshes, mesh);
    }
    for (u32 i = 0; i < node->mNumChildren; i++) {
        modelProcessNode(arena, model, node->mChildren[i], scene);
    }
}

void modelLoad(Arena *arena, Model *model, char *path) {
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
    modelProcessNode(arena, model, scene->mRootNode, scene);
}

//---------------------------------------------------------------------------------------------------
// assimp skin model
//---------------------------------------------------------------------------------------------------
void vertexSkinSetBoneDataToDefault(VertexSkin *vertex) {
    for (i32 i = 0; i < max_bone_influence; i++) {
        vertex->boneids[i] = -1;
        vertex->weights[i] = 0.f;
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
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(VertexSkin), (void*)offsetof(VertexSkin, pos));

    // nor
    glEnableVertexAttribArray(1);  
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(VertexSkin), (void*)(offsetof(VertexSkin, nor)));

    // tex
    glEnableVertexAttribArray(2);  
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(VertexSkin), (void*)(offsetof(VertexSkin, tex)));

    // boneids
    glEnableVertexAttribArray(5);  
    glVertexAttribIPointer(5, 4, GL_INT, sizeof(VertexSkin), (void*)(offsetof(VertexSkin, boneids)));

    // weights
    glEnableVertexAttribArray(6);
    glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(VertexSkin), (void*)(offsetof(VertexSkin, weights)));

    glBindVertexArray(0);
    return;
}

void meshSkinProcess(Arena *arena, MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene) {
    for (u32 i = 0; i < aimesh->mNumVertices; i++) {
        VertexSkin vertex = {
            // might have to use AssimpGLMHelpers here...
            .pos = ai2glm_vec3s(aimesh->mVertices[i]),
            .nor = ai2glm_vec3s(aimesh->mNormals[i]),
            .tex = ai2glm_vec3s(aimesh->mTextureCoords[0][i]),
        };
        vertexSkinSetBoneDataToDefault(&vertex);
        Array_VertexSkin_append(arena, &mesh->vertices, vertex);
    }
    for (u32 i = 0; i < aimesh->mNumFaces; i++) {
        struct aiFace aiface = aimesh->mFaces[i];
        for (u32 j = 0; j < aiface.mNumIndices; j++) {
            Array_u32_append(arena, &mesh->indices, aiface.mIndices[j]);
        }
    }
    meshSkinExtractIdAndWeight(arena, mesh, aimesh, scene);
    // printf("Number of Bones = %d\n", aimesh->mNumBones);
    // printf("Number of Entries = %llu\n", mesh->boneinfomap.length);

    i32 count = 0;
    MapIterator_BoneInfo boneinfoiterator = MapIterator_BoneInfo_create(arena, &mesh->boneinfomap);
    while (MapIterator_BoneInfo_next(arena, &boneinfoiterator)) {
        char const *name = boneinfoiterator.key;
        i32 id = boneinfoiterator.val.id;
        mat4s xform = boneinfoiterator.val.offset;
        count += 1;
        // printf("[%d] id = %d, name = %s, offset = {%f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f}\n", 
        //     count, id, name, xform.m00, xform.m01, xform.m02, xform.m03, xform.m10, xform.m11, xform.m12, xform.m13, xform.m20, xform.m21, xform.m22, xform.m23, xform.m30, xform.m31, xform.m32, xform.m33
        // );
    }
    // printf("count = %d\n", count);
}

void meshSkinExtractIdAndWeight(Arena *arena, MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene) {
    for (i32 bonecount = 0; bonecount < aimesh->mNumBones; bonecount++) {
        i32 boneid = -1;
        const char *bonename = aimesh->mBones[bonecount]->mName.data;
        if (!Map_BoneInfo_get(arena, &mesh->boneinfomap, bonename)) {
            BoneInfo boneinfo;
            boneinfo.id = mesh->bonecounter;
            struct aiMatrix4x4 aimatrix = aimesh->mBones[bonecount]->mOffsetMatrix;
            boneinfo.offset = ai2glm_mat4s(aimatrix);
            Map_BoneInfo_set(arena, &mesh->boneinfomap, bonename, boneinfo);
            boneid = mesh->bonecounter;
            mesh->bonecounter += 1;
        } else {
            BoneInfo *boneinfo = Map_BoneInfo_get(arena, &mesh->boneinfomap, bonename);
            boneid = boneinfo->id;
        }
        assert(boneid != -1);
        // weights
        struct aiVertexWeight *weights = aimesh->mBones[bonecount]->mWeights;
        int numweights = aimesh->mBones[bonecount]->mNumWeights;
        for (i32 weightcount = 0; weightcount < numweights; weightcount++) {
            // printf("weightcount = %d\n", weightcount);
            i32 vertexid = weights[weightcount].mVertexId;
            f32 weight = weights[weightcount].mWeight;
            assert(vertexid <= mesh->vertices.length);
            vertexSkinSetBoneData(&mesh->vertices.data[vertexid], boneid, weight);
        }
        // printf("bonecount = %d\n", bonecount);
        // printf("bonecounter = %d\n", mesh->bonecounter);
        // printf("boneid = %d\n", boneid);
        // printf("\n");
    }
    mesh->bonecounter = 0;
}

void modelSkinLoad(Arena *arena, ModelSkin *model, char *path) {
    // const struct aiScene *scene = aiImportFile(path, aiProcess_Triangulate);
    struct aiPropertyStore *store = aiCreatePropertyStore();
    aiSetImportPropertyInteger(store, AI_CONFIG_PP_LBW_MAX_WEIGHTS, max_bone_influence);
    // const struct aiScene *scene = aiImportFile(animationpath, aiProcess_Triangulate | aiProcess_LimitBoneWeights);
    const struct aiScene* scene = aiImportFileExWithProperties(path, aiProcess_Triangulate | aiProcess_LimitBoneWeights, NULL, store);
    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        printf("njin::assimp::error::%s\n", aiGetErrorString());
        return;
    }
    bstring result = cstr2bstr("C:/devel/njin/");
    int pathlastslashpos = binstrr(cstr2bstr(path), cstr2bstr(path)->slen, cstr2bstr("/"));
    bconcat(result, bmidstr(cstr2bstr(path), 0, pathlastslashpos));
    model->directory = bstr2cstr(result, '\0');
    printf("njin::assimp::model->directory = '%s'\n", model->directory);
    bdestroy(result);
    modelSkinProcessNode(arena, model, scene->mRootNode, scene);
}

void modelSkinProcessNode(Arena *arena, ModelSkin *model, struct aiNode *node, const struct aiScene *scene) {
    for (u32 i = 0; i < node->mNumMeshes; i++) {
        struct aiMesh *aimesh = scene->mMeshes[node->mMeshes[i]];
        MeshSkin meshskin = {0};
        meshskin.boneinfomap = *Map_BoneInfo_create(arena);
        meshSkinProcess(arena, &meshskin, aimesh, scene);
        Array_MeshSkin_append(arena, &model->meshes, meshskin);
    }
    for (u32 i = 0; i < node->mNumChildren; i++) {
        modelSkinProcessNode(arena, model, node->mChildren[i], scene);
    }
}

//---------------------------------------------------------------------------------------------------
// bone
//---------------------------------------------------------------------------------------------------
Bone boneInitialize(Arena *arena, const char *name, i32 id, const struct aiNodeAnim *channel) {
    Bone result = (Bone) { 
        .name = name, 
        .id = id, 
        .localtransform = glms_mat4_identity() 
    };
    result.npositions = channel->mNumPositionKeys;
    for (i32 i = 0; i < result.npositions; i++) {
        struct aiVector3D aiposition = channel->mPositionKeys[i].mValue;
        f32 timestamp = channel->mPositionKeys[i].mTime;
        // printf("timestamp[%d] = %f\n", i, timestamp);
        KeyPosition data = {
            .position = ai2glm_vec3s(aiposition),
            .timestamp = timestamp,
        };
        Array_KeyPosition_append(arena, &result.positions, data);
    }
    result.nrotations = channel->mNumRotationKeys;
    for (i32 i = 0; i < result.nrotations; i++) {
        struct aiQuaternion aiorient = channel->mRotationKeys[i].mValue;
        f32 timestamp = channel->mRotationKeys[i].mTime;
        KeyRotation data = {
            .orient = ai2glm_versors(aiorient),
            .timestamp = timestamp,
        };
        Array_KeyRotation_append(arena, &result.rotations, data);
    }
    result.nscales = channel->mNumScalingKeys;
    for (i32 i = 0; i < result.nscales; i++) {
        struct aiVector3D aiscale = channel->mScalingKeys[i].mValue;
        f32 timestamp = channel->mScalingKeys[i].mTime;
        KeyScale data = {
            .scale = ai2glm_vec3s(aiscale),
            .timestamp = timestamp,
        };
        Array_KeyScale_append(arena, &result.scales, data);
    }
    return result;
}

void boneUpdate(Bone *bone, f32 animationtime) {
    mat4s translation = boneInterpolatePosition(bone, animationtime);
    mat4s rotation = boneInterpolateRotation(bone, animationtime);
    mat4s scale = boneInterpolateScale(bone, animationtime);
    mat4s result = glms_mat4_identity();
    result = glms_mat4_mul(result, translation);
    result = glms_mat4_mul(result, rotation);
    result = glms_mat4_mul(result, scale);
    bone->localtransform = result;
}

i32 boneGetPositionIndex(Bone *bone, f32 animationtime) {
    // printf("npos = %d\n", bone->npositions);
    // printf("len = %llu\n", bone->positions.length);
    for (i32 i = 0; i < bone->npositions - 1; i++) {
        // printf("[%d]: animtime = %f : bonetimestamp = %f\n", i, animationtime, bone->positions.data[i + 1].timestamp);
        if (animationtime < bone->positions.data[i + 1].timestamp) {
            // printf("i = %d\n", i);
            return i;
        }
    }
    __debugbreak();
    return -1;
}

i32 boneGetRotationIndex(Bone *bone, f32 animationtime) {
    for (i32 i = 0; i < bone->nrotations - 1; i++) {
        if (animationtime < bone->rotations.data[i + 1].timestamp) {
            return i;
        }
    }
    __debugbreak();
    return -1;
}

i32 boneGetScaleIndex(Bone *bone, f32 animationtime) {
    for (i32 i = 0; i < bone->nscales - 1; i++) {
        if (animationtime < bone->scales.data[i + 1].timestamp) {
            return i;
        }
    }
    __debugbreak();
    return -1;
}

i32 boneGetScaleFactor(Bone *bone, f32 lasttimestep, f32 nexttimestep, f32 animationtime) {
    f32 scalefactor = 0.f;
    f32 midwaylength = animationtime - lasttimestep;
    f32 framesdiff = nexttimestep - lasttimestep;
    scalefactor = midwaylength / framesdiff;
    return scalefactor;
}

mat4s boneInterpolatePosition(Bone *bone, f32 animationtime) {
    if (1 == bone->npositions) {
        return glms_translate(glms_mat4_identity(), bone->positions.data[0].position);
    }
    i32 p0i = boneGetPositionIndex(bone, animationtime);
    i32 p1i = p0i + 1;
    f32 scalefactor = boneGetScaleFactor(bone, bone->positions.data[p0i].timestamp, bone->positions.data[p1i].timestamp, animationtime);
    vec3s finalposition = glms_vec3_mix(bone->positions.data[p0i].position,  bone->positions.data[p1i].position, scalefactor);
    return glms_translate(glms_mat4_identity(), finalposition);
}

mat4s boneInterpolateRotation(Bone *bone, f32 animationtime) {
    if (1 == bone->nrotations) {
        versors rotation = glms_quat_normalize(bone->rotations.data[0].orient);
        return glms_quat_mat4(rotation);
    }
    i32 p0i = boneGetRotationIndex(bone, animationtime);
    i32 p1i = p0i + 1;
    f32 scalefactor = boneGetScaleFactor(bone, bone->rotations.data[p0i].timestamp, bone->rotations.data[p1i].timestamp, animationtime);
    versors finalrotation = glms_quat_slerp(bone->rotations.data[p0i].orient, bone->rotations.data[p1i].orient, scalefactor);
    finalrotation = glms_quat_normalize(finalrotation);
    return glms_quat_mat4(finalrotation);
}

mat4s boneInterpolateScale(Bone *bone, f32 animationtime) {
    if (1 == bone->nscales) {
        return glms_scale(glms_mat4_identity(), bone->scales.data[0].scale);
    }
    i32 p0i = boneGetScaleIndex(bone, animationtime);
    i32 p1i = p0i + 1;
    f32 scalefactor = boneGetScaleFactor(bone, bone->scales.data[p0i].timestamp, bone->scales.data[p1i].timestamp, animationtime);
    vec3s finalscale = glms_vec3_mix(bone->scales.data[p0i].scale, bone->scales.data[p1i].scale, scalefactor);
    return glms_scale(glms_mat4_identity(), finalscale);
}

//---------------------------------------------------------------------------------------------------
// animation
//---------------------------------------------------------------------------------------------------
Animation animationInitialize(Arena *arena, ModelSkin *model, char const *animationpath) {
    struct aiPropertyStore *store = aiCreatePropertyStore();
    aiSetImportPropertyInteger(store, AI_CONFIG_PP_LBW_MAX_WEIGHTS, max_bone_influence);
    // const struct aiScene *scene = aiImportFile(animationpath, aiProcess_Triangulate | aiProcess_LimitBoneWeights);
    const struct aiScene* scene = aiImportFileExWithProperties( animationpath, aiProcess_LimitBoneWeights, NULL, store);
    aiReleasePropertyStore(store);
    if (!(scene && scene->mRootNode)) {
        __debugbreak();
    }
    // assert(scene && scene->mRootNode);
    struct aiAnimation *aianim = scene->mAnimations[0];
    Animation result = {
        .duration = aianim->mDuration,
        .tickspersecond = aianim->mTicksPerSecond,
        // .boneinfomap = model->meshes.data->boneinfomap,
    };
    animationReadHierarchyData(arena, &result, &result.rootnode, scene->mRootNode);
    animationReadMissingBones(arena, &result, *aianim, model);
    // result.boneinfomap = model->meshes.data->boneinfomap;
    return result;
}

Bone *animationFindBone(Animation *animation, const char *name) {
    for (i32 i = 0; i < animation->bones.length; i++) {
        if (strcmp(animation->bones.data[i].name, name) == 0) {
            return &animation->bones.data[i];
        }
    }
    return NULL;
}

void animationReadMissingBones(Arena *arena, Animation *animation, struct aiAnimation aianim, ModelSkin *model) {
    i32 channellength = aianim.mNumChannels;

    for (i32 j = 0; j < model->meshes.length; j++) {
        Map_BoneInfo boneinfomap = model->meshes.data[j].boneinfomap;
        // i32 bonecount = model->meshes.data[j].bonecounter;
        i32 bonecount = model->meshes.data[j].boneinfomap.length;
        // i32 bonecount = animation->bones.length;

        for (i32 i = 0; i < channellength; i++) {
            struct aiNodeAnim *channel = aianim.mChannels[i];
            char *bonename = channel->mNodeName.data;
            // Assume that properly read in
            if (!Map_BoneInfo_get(arena, &boneinfomap, bonename)) {
                bonecount += 1;
                BoneInfo boneinfo = { .id = bonecount };
                Map_BoneInfo_set(arena, &boneinfomap, bonename, boneinfo);
                // BoneInfo *boneinfo = Map_BoneInfo_get(&boneinfomap, bonename);
                // boneinfo->id = bonecount;
                // bonecount += 1;
            }
            BoneInfo *boneinfo = Map_BoneInfo_get(arena, &boneinfomap, bonename);
            // "root_$AssimpFbx$_Translation" <---- wtf is this?
            if (boneinfo) { 
                // || strcmp(bonename, "root_$AssimpFbx$_Translation") == 0 
                // || strcmp(bonename, "root_$AssimpFbx$_Rotation") == 0 
                // || strcmp(bonename, "root_$AssimpFbx$_Scaling") == 0 ) { 
                Array_Bone_append(arena, &animation->bones, boneInitialize(arena, bonename, boneinfo->id, channel));
            }
        }
        // Map_BoneInfo_destroy(
        animation->boneinfomap = boneinfomap;
    }
}

void animationReadHierarchyData(Arena *arena, Animation *animation, AssimpNodeData *dest, const struct aiNode *src) {
    assert(src);
    dest->name = src->mName.data;
    dest->transformation = ai2glm_mat4s(src->mTransformation);
    dest->childrencount = src->mNumChildren;
    dest->children = Array_AssimpNodeData_reserve(arena, src->mNumChildren);
    for (i32 i = 0; i < src->mNumChildren; i++) {
        AssimpNodeData newdata = {0};
        animationReadHierarchyData(arena, animation, &newdata, src->mChildren[i]);
        Array_AssimpNodeData_append(arena, &dest->children, newdata);
    }
}

//---------------------------------------------------------------------------------------------------
// animator
//---------------------------------------------------------------------------------------------------
Animator animatorInitialize(Arena *arena, Animation *animation) {
    Animator animator = {
        .currentanimationtime = 0.f,
        .currentanimation = animation,
        .finalbonematrices = Array_mat4s_reserve(arena, max_bones),
    };
    for (i32 i = 0; i < max_bones; i++) {
        Array_mat4s_append(arena, &animator.finalbonematrices, glms_mat4_identity());
        // animator.finalbonematrices.data[i] = glms_mat4_identity();
        // animator.finalbonematrices.length += 1;
    }
    return animator;
}

void animatorUpdateAnimation(Arena *arena, Animator *animator, MeshSkin *mesh, f32 deltatime) {
    animator->deltatime = deltatime;
    if (animator->currentanimation->bones.data == NULL) {
        __debugbreak();
    }
    if (animator->currentanimation) {
        animator->currentanimationtime += animator->currentanimation->tickspersecond * deltatime;
        // animator->currentanimationtime -= 0.1f;
        animator->currentanimationtime = fmod(animator->currentanimationtime, animator->currentanimation->duration);
        animatorCalculateBoneTransform(arena, animator, mesh, &animator->currentanimation->rootnode, glms_mat4_identity());
    }
    // for (i32 k = 0; k < max_bones; k++) {
    //     Array_mat4s transforms = animator->finalbonematrices;
    //     printf("val[%d] = {\n%f, %f, %f, %f,\n%f, %f, %f, %f,\n%f, %f, %f, %f,\n%f, %f, %f, %f\n}\n", 
    //         k,
    //         transforms.data[k].m00, transforms.data[k].m01, transforms.data[k].m02, transforms.data[k].m03, 
    //         transforms.data[k].m10, transforms.data[k].m11, transforms.data[k].m12, transforms.data[k].m13, 
    //         transforms.data[k].m20, transforms.data[k].m21, transforms.data[k].m22, transforms.data[k].m23, 
    //         transforms.data[k].m30, transforms.data[k].m31, transforms.data[k].m32, transforms.data[k].m33
    //     );
    // }
    // printf("end\n");
}

void animatorPlayAnimation(Animator *animator, Animation *animation) {
    animator->currentanimation = animation;
    animator->currentanimationtime = 0.f;
}

// void animatorCalculateBoneTransform(Arena *arena, Animator *animator, const AssimpNodeData *node, mat4s parenttransform) {
void animatorCalculateBoneTransform(Arena *arena, Animator *animator, MeshSkin *mesh, const AssimpNodeData *node, mat4s parenttransform) {
    char const *nodename = node->name;
    mat4s nodetransform = node->transformation;

    Bone *bone = animationFindBone(animator->currentanimation, nodename);
    if (bone) {
        boneUpdate(bone, animator->currentanimationtime);
        nodetransform = bone->localtransform;
    }

    mat4s globaltransformation = glms_mat4_mul(parenttransform, nodetransform);
    // Map_BoneInfo boneinfomap = animator->currentanimation->boneinfomap;
    Map_BoneInfo boneinfomap = mesh->boneinfomap;
    // MapIterator_BoneInfo boneinfoiterator = MapIterator_BoneInfo_create(&boneinfomap);
    // while (MapIterator_BoneInfo_next(&boneinfoiterator)) {
    //     i32 index = boneinfoiterator.val.id;
    //     mat4s offset = boneinfoiterator.val.offset;
    //     animator->finalbonematrices.data[index] = glms_mat4_mul(globaltransformation, offset);
    // }
    BoneInfo *boneinfo = Map_BoneInfo_get(arena, &boneinfomap, nodename);
    if (boneinfo) {
        i32 index = boneinfo->id;
        mat4s offset = boneinfo->offset;
        animator->finalbonematrices.data[index] = glms_mat4_mul(globaltransformation, offset);
    }
    for (i32 i = 0; i < node->childrencount; i++) {
        animatorCalculateBoneTransform(arena, animator, mesh, &node->children.data[i], globaltransformation);
    }
}

f32 animationGetFrames(Animation *animation) {
    return animation->duration / animation->tickspersecond;
}
