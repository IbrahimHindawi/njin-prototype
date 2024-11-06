#include "sops.h"

// #include <glad/gl.h>
#include <glad/glad.h>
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
            .pos = { aimesh->mVertices[i].x, aimesh->mVertices[i].z, aimesh->mVertices[i].y },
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
void vertexSkinSetBoneDataToDefault(VertexSkin *vertex) {
    for (i32 i = 0; i < max_bone_influence; i++) {
        vertex->boneids[i] = -1;
        vertex->weights[i] = 0.f;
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

void meshSkinProcess(MeshSkin *mesh, struct aiMesh *aimesh, const struct aiScene *scene) {
    for (u32 i = 0; i < aimesh->mNumVertices; i++) {
        VertexSkin vertex = {
            // might have to use AssimpGLMHelpers here...
            .pos = { aimesh->mVertices[i].x, aimesh->mVertices[i].z, aimesh->mVertices[i].y },
            .nor = { aimesh->mNormals[i].x, aimesh->mNormals[i].y, aimesh->mNormals[i].z },
            .tex = { aimesh->mTextureCoords[0][i].x, aimesh->mTextureCoords[0][i].y, 0.f },
        };
        vertexSkinSetBoneDataToDefault(&vertex);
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
        // printf("bonecount = %d\n", bonecount);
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
            // boneinfo.offset = (mat4s) {
            //     .m00 = aimatrix.a1, .m10 = aimatrix.a2, .m20 = aimatrix.a3, .m30 = aimatrix.a4,
            //     .m01 = aimatrix.b1, .m11 = aimatrix.b2, .m21 = aimatrix.b3, .m31 = aimatrix.b4,
            //     .m02 = aimatrix.c1, .m12 = aimatrix.c2, .m22 = aimatrix.c3, .m32 = aimatrix.c4,
            //     .m03 = aimatrix.d1, .m13 = aimatrix.d2, .m23 = aimatrix.d3, .m33 = aimatrix.d4,
            // };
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
            // printf("weightcount = %d\n", weightcount);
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
        mesh.boneinfomap = *hkHashMap_BoneInfo_create();
        meshSkinProcess(&mesh, aimesh, scene);
        hkArray_MeshSkin_append(&model->meshes, mesh);
    }
    for (u32 i = 0; i < node->mNumChildren; i++) {
        modelSkinProcessNode(model, node->mChildren[i], scene);
    }
}

//---------------------------------------------------------------------------------------------------
// bone
//---------------------------------------------------------------------------------------------------
Bone boneInitialize(const char *name, i32 id, const struct aiNodeAnim *channel) {
    Bone result = (Bone) { .name = name, .id = id, .localtransform = glms_mat4_identity() };
    result.npositions = channel->mNumPositionKeys;
    for (i32 i = 0; i < result.npositions; i++) {
        struct aiVector3D aiposition = channel->mPositionKeys[i].mValue;
        f32 timestamp = channel->mPositionKeys[i].mTime;
        // printf("timestamp[%d] = %f\n", i, timestamp);
        KeyPosition data = {
            .position = { .x = aiposition.x, .y = aiposition.z, .z = aiposition.y },
            .timestamp = timestamp,
        };
        hkArray_KeyPosition_append(&result.positions, data);
    }
    result.nrotations = channel->mNumRotationKeys;
    for (i32 i = 0; i < result.nrotations; i++) {
        struct aiQuaternion aiorient = channel->mRotationKeys[i].mValue;
        f32 timestamp = channel->mRotationKeys[i].mTime;
        KeyRotation data = {
            .orient = { .x = aiorient.x, .y = aiorient.y, .z = aiorient.z, .w = aiorient.w },
            // .orient = { .x = aiorient.w, .y = aiorient.x, .z = aiorient.y, .w = aiorient.z },
            .timestamp = timestamp,
        };
        hkArray_KeyRotation_append(&result.rotations, data);
    }
    result.nscales = channel->mNumScalingKeys;
    for (i32 i = 0; i < result.nscales; i++) {
        struct aiVector3D aiscale = channel->mScalingKeys[i].mValue;
        f32 timestamp = channel->mScalingKeys[i].mTime;
        KeyScale data = {
            .scale = { .x = aiscale.x, .y = aiscale.y, .z = aiscale.z },
            .timestamp = timestamp,
        };
        hkArray_KeyScale_append(&result.scales, data);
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
}

i32 boneGetRotationIndex(Bone *bone, f32 animationtime) {
    for (i32 i = 0; i < bone->nrotations - 1; i++) {
        if (animationtime < bone->rotations.data[i + 1].timestamp) {
            return i;
        }
    }
    __debugbreak();
}

i32 boneGetScaleIndex(Bone *bone, f32 animationtime) {
    for (i32 i = 0; i < bone->nscales - 1; i++) {
        if (animationtime < bone->scales.data[i + 1].timestamp) {
            return i;
        }
    }
    __debugbreak();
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
Animation animationInitialize(char *animationpath, ModelSkin *model) {
    const struct aiScene *scene = aiImportFile(animationpath, aiProcess_Triangulate);
    assert(scene && scene->mRootNode);
    struct aiAnimation *aianim = scene->mAnimations[0];
    Animation result = {
        .duration = aianim->mDuration,
        .tickspersecond = aianim->mTicksPerSecond,
    };
    animationReadHierarchyData(&result, &result.rootnode, scene->mRootNode);
    animationReadMissingBones(&result, *aianim, model);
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

void animationReadMissingBones(Animation *animation, struct aiAnimation aianim, ModelSkin *model) {
    i32 size = aianim.mNumChannels;

    for (i32 j = 0; j < model->meshes.length; j++) {
        hkHashMap_BoneInfo boneinfomap = model->meshes.data[j].boneinfomap;
        i32 bonecount = model->meshes.data[j].bonecounter;

        for (i32 i = 0; i < size; i++) {
            struct aiNodeAnim *channel = aianim.mChannels[i];
            char *bonename = channel->mNodeName.data;
            if (hkHashMap_BoneInfo_get(&boneinfomap, bonename)) {
                BoneInfo *boneinfo = hkHashMap_BoneInfo_get(&boneinfomap, bonename);
                boneinfo->id = bonecount;
                bonecount += 1;
            }
            hkArray_Bone_append(&animation->bones, boneInitialize(bonename, hkHashMap_BoneInfo_get(&boneinfomap, bonename)->id, channel));
        }
        animation->boneinfomap = boneinfomap;
        // hkHashMap_BoneInfo_destroy(
    }
}

void animationReadHierarchyData(Animation *animation, AssimpNodeData *dest, const struct aiNode *src) {
    assert(src);
    dest->name = src->mName.data;
     dest->transformation = (mat4s) {
         .m00 = src->mTransformation.a1, .m01 = src->mTransformation.a2, .m02 = src->mTransformation.a3, .m03 = src->mTransformation.a4,
         .m10 = src->mTransformation.b1, .m11 = src->mTransformation.b2, .m12 = src->mTransformation.b3, .m13 = src->mTransformation.b4,
         .m20 = src->mTransformation.c1, .m21 = src->mTransformation.c2, .m22 = src->mTransformation.c3, .m23 = src->mTransformation.c4,
         .m30 = src->mTransformation.d1, .m31 = src->mTransformation.d2, .m32 = src->mTransformation.d3, .m33 = src->mTransformation.d4,
     };
    // dest->transformation = (mat4s) {
    //     .m00 = src->mTransformation.a1, .m10 = src->mTransformation.a2, .m20 = src->mTransformation.a3, .m30 = src->mTransformation.a4,
    //     .m01 = src->mTransformation.b1, .m11 = src->mTransformation.b2, .m21 = src->mTransformation.b3, .m31 = src->mTransformation.b4,
    //     .m02 = src->mTransformation.c1, .m12 = src->mTransformation.c2, .m22 = src->mTransformation.c3, .m32 = src->mTransformation.c4,
    //     .m03 = src->mTransformation.d1, .m13 = src->mTransformation.d2, .m23 = src->mTransformation.d3, .m33 = src->mTransformation.d4,
    // };
    dest->childrencount = src->mNumChildren;
    for (i32 i = 0; i < src->mNumChildren; i++) {
        AssimpNodeData newdata = {0};
        animationReadHierarchyData(animation, &newdata, src->mChildren[i]);
        hkArray_AssimpNodeData_append(&dest->children, newdata);
    }
}

Animator animatorInitialize(Animation *animation) {
    Animator animator = {
        .currenttime = 0.f,
        .currentanimation = animation,
        .finalbonematrices = hkArray_mat4s_create(100), // 100 is max bone length
    };
    for (i32 i = 0; i < 100; i++) {
        animator.finalbonematrices.data[i] = glms_mat4_identity();
    }
    return animator;
}

void animatorUpdateAnimation(Animator *animator, f32 deltatime) {
    animator->deltatime = deltatime;
    if (animator->currentanimation) {
        animator->currenttime += animator->currentanimation->tickspersecond * deltatime;
        // animator->currenttime -= 0.1f;
        animator->currenttime = fmod(animator->currenttime, animator->currentanimation->duration);
        animatorCalculateBoneTransform(animator, &animator->currentanimation->rootnode, glms_mat4_identity());
    }
}

void animatorPlayAnimation(Animator *animator, Animation *animation) {
    animator->currentanimation = animation;
    animator->currenttime = 0.f;
}

void animatorCalculateBoneTransform(Animator *animator, const AssimpNodeData *node, mat4s parenttransform) {
    char *nodename = node->name;
    mat4s nodetransform = node->transformation;

    Bone *bone = animationFindBone(animator->currentanimation, nodename);
    if (bone) {
        boneUpdate(bone, animator->currenttime);
        nodetransform = bone->localtransform;
    }

    mat4s globaltransformation = glms_mat4_mul(parenttransform, nodetransform);
    hkHashMap_BoneInfo boneinfomap = animator->currentanimation->boneinfomap;
    BoneInfo *boneinfo = hkHashMap_BoneInfo_get(&boneinfomap, nodename);
    if (boneinfo) {
        i32 index = boneinfo->id;
        mat4s offset = boneinfo->offset;
        animator->finalbonematrices.data[index] = glms_mat4_mul(globaltransformation, offset);
    }
    for (i32 i = 0; i < node->childrencount; i++) {
        animatorCalculateBoneTransform(animator, &node->children.data[i], globaltransformation);
    }
}
