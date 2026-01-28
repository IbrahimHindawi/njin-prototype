#pragma once
// #ifndef SOPS_H
// #define SOPS_H
#include <core.h>

#include <cglm/struct.h>

#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include "AssimpNodeData.h"
#include "BoneInfo.h"
#include <Array.h>
#include <Map.h>

#include <core.h>
#include <saha.h>


//---------------------------------------------------------------------------------------------------
// sops
//---------------------------------------------------------------------------------------------------

typedef struct sops_mesh sops_mesh;
struct sops_mesh {
    f32 *vertices;
    u32 vertices_count;
    u32 *indices;
    u32 indices_count;
    u32 vao;
    u32 vbo;
    u32 ebo;
};

// h2o
void sops_mesh_vao_gen(sops_mesh *mesh_data);
// #define sops_mesh_initialize(meshname) MeshDataInitialize_(meshname##_vertices, sizeofarray(meshname##_vertices), meshname##_indices, sizeofarray(meshname##_indices))
// sops_mesh MeshDataInitialize_(const f32 *vertices, u32 vertices_count, const u32 *indices, u32 indices_count);
void sops_mesh_vao_gen_pos(sops_mesh *mesh_data);
sops_mesh sops_mesh_initialize(const char *path);
void sops_mesh_deinitialize(sops_mesh *mesh_data);

//---------------------------------------------------------------------------------------------------
// assimp model
//---------------------------------------------------------------------------------------------------
typedef struct sops_vertex sops_vertex;
struct sops_vertex {
    vec3s pos;
    vec3s nor;
    vec3s tex;
};

// todo(ibrahim): why do we have njinTexture and sops_texture?
typedef struct sops_texture sops_texture;
struct sops_texture {
    u32 id;
    char *type;
};

// typedef struct Mesh Mesh;
// struct Mesh {
//     Array_sops_vertex vertices;
//     Array_u32 indices;
//     Array_sops_texture textures;
//     u32 vao;
//     u32 vbo;
//     u32 ebo;
// };
// void meshSetupRender(Mesh *mesh);
// void meshProcess(memops_arena *arena, Mesh *mesh, struct aiMesh *aimesh, const struct aiScene *scene);

// typedef struct Model Model;
// struct Model {
//     Array_Mesh meshes;
//     char *directory;
// };
// void modelLoad(memops_arena *arena, Model *model, char *path);
// void modelProcessNode(memops_arena *arena, Model *model, struct aiNode *node, const struct aiScene *scene);

//---------------------------------------------------------------------------------------------------
// assimp skin model
//---------------------------------------------------------------------------------------------------
#define max_bones 100
#define max_bone_influence 4
typedef struct sops_vertex_skin sops_vertex_skin;
struct sops_vertex_skin {
    vec3s pos;
    vec3s nor;
    vec3s tex;
    // vec3s tan;
    // vec3s bitan;
    i32 boneids[max_bone_influence];
    f32 weights[max_bone_influence];
};
void sops_vertex_skin_set_bone_data_to_default(sops_vertex_skin *vertex);
void sops_vertex_skin_set_bone_data(sops_vertex_skin *vertex, i32 boneid, f32 weight);

// #include "BoneInfo.h"

typedef struct sops_mesh_skin sops_mesh_skin;
struct sops_mesh_skin {
    Array_sops_vertex_skin vertices;
    Array_u32 indices;
    Array_sops_texture textures;
    Map_sops_bone_info boneinfomap;
    i32 bone_counter;
    u32 vao;
    u32 vbo;
    u32 ebo;
};
void sops_mesh_skin_setup_render(sops_mesh_skin *mesh);
void sops_mesh_skin_extract_id_and_weight(memops_arena *arena, sops_mesh_skin *mesh, struct aiMesh *aimesh, const struct aiScene *scene);
void sops_mesh_skin_process(memops_arena *arena, sops_mesh_skin *mesh, struct aiMesh *aimesh, const struct aiScene *scene);

typedef struct sops_model_skin sops_model_skin;
struct sops_model_skin {
    Array_sops_mesh_skin meshes;
    char *directory;
};
void sops_model_skin_load(memops_arena *arena, sops_model_skin *model, char *path);
void sops_model_skin_process_node(memops_arena *arena, sops_model_skin *model, struct aiNode *node, const struct aiScene *scene);

//---------------------------------------------------------------------------------------------------
// bone
//---------------------------------------------------------------------------------------------------
typedef struct sops_key_position sops_key_position;
struct sops_key_position {
    vec3s position;
    f32 timestamp;
};

typedef struct sops_key_rotation sops_key_rotation;
struct sops_key_rotation {
    versors orient;
    f32 timestamp;
};

typedef struct sops_key_scale sops_key_scale;
struct sops_key_scale {
    vec3s scale;
    f32 timestamp;
};

typedef struct sops_bone sops_bone;
struct sops_bone {
    Array_sops_key_position positions;
    i32 npositions;
    Array_sops_key_rotation rotations;
    i32 nrotations;
    Array_sops_key_scale scales;
    i32 nscales;
    mat4s local_transform;
    char const *name;
    i32 id;
};
sops_bone sops_bone_initialize(memops_arena *arena, const char *name, i32 id, const struct aiNodeAnim *channel);
void sops_bone_update(sops_bone *bone, f32 animationtime);
i32 sops_bone_get_position_index(sops_bone *bone, f32 animationtime);
i32 sops_bone_get_rotation_index(sops_bone *bone, f32 animationtime);
i32 sops_bone_get_scale_index(sops_bone *bone, f32 animationtime);
i32 sops_bone_get_scale_factor(sops_bone *bone, f32 lasttimestep, f32 nexttimestep, f32 animationtime);
mat4s sops_bone_interpolate_position(sops_bone *bone, f32 animationtime);
mat4s sops_bone_interpolate_rotation(sops_bone *bone, f32 animationtime);
mat4s sops_bone_interpolate_scale(sops_bone *bone, f32 animationtime);

//---------------------------------------------------------------------------------------------------
// animation
//---------------------------------------------------------------------------------------------------
typedef struct sops_animation sops_animation;
struct sops_animation {
    Array_sops_bone bones;
    AssimpNodeData root_node;
    Map_sops_bone_info boneinfomap;
    f32 duration;
    i32 ticks_per_second;
};
sops_animation sops_animation_initialize(memops_arena *arena, sops_model_skin *model, char const *animationpath);
sops_bone *sops_animation_find_bone(sops_animation *animation, char const *name);
void sops_animation_read_missing_bones(memops_arena *arena, sops_animation *animation, struct aiAnimation aianim, sops_model_skin *model);
void sops_animation_read_hierarchy_data(memops_arena *arena, sops_animation *animation, AssimpNodeData *dest, const struct aiNode *src);
f32 sops_animation_get_frames(sops_animation *animation);

typedef struct sops_animator sops_animator;
struct sops_animator {
    Array_mat4s final_bone_matrices;
    sops_animation *current_animation;
    f32 current_animation_time;
    f32 deltatime;
};
sops_animator sops_animator_initialize(memops_arena *arena, sops_animation *animation);
void sops_animator_update_animation(memops_arena *arena, sops_animator *animator, sops_mesh_skin *mesh, f32 deltatime);
void sops_animator_play_animation(sops_animator *animator, sops_animation *animation);
void sops_animator_calculate_bone_transform(memops_arena *arena, sops_animator *animator, sops_mesh_skin *mesh, const AssimpNodeData *node, mat4s parenttransform);


typedef enum njin_res_mesh_id njin_res_mesh_id;
enum njin_res_mesh_id {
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
    resource_mesh_slash,
    resource_mesh_slashf,
    resource_mesh_slashp,
    resource_mesh_slasht,
    resource_mesh_slashu,
    resource_mesh_landscape,
    resource_mesh_triangle,
    resource_mesh_count
};
extern sops_mesh njin_res_mesh_array[resource_mesh_count];

typedef enum njin_res_meshskin_id njin_res_meshskin_id;
enum  njin_res_meshskin_id {
    resource_meshskin_g,
    resource_meshskin_goat,
    resource_meshskin_d,
    resource_meshskin_count,
};
extern sops_model_skin njin_res_modelskin_array[resource_meshskin_count];

typedef enum njin_res_anim_id njin_res_anim_id;
enum njin_res_anim_id {
    // goat
    resource_anim_goat_idle,
    resource_anim_goat_run,
    resource_anim_goat_main,
    resource_anim_goat_shout,
    resource_anim_goat_magic,
    resource_anim_goat_trait,
    resource_anim_goat_power,
    resource_anim_goat_dash,
    resource_anim_goat_interact,
    resource_anim_goat_ultimate,
    // enemy
    resource_anim_idle,
    resource_anim_run,
    resource_anim_main,
    resource_anim_shout,
    resource_anim_magic,
    resource_anim_trait,
    resource_anim_power,
    resource_anim_dash,
    resource_anim_interact,
    resource_anim_ultimate,
    resource_anim_swipeslow,
    resource_anim_powerslow,
    resource_anim_count,
};
extern sops_animation njin_res_anim_array[resource_anim_count];
