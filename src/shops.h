#pragma once
#include <core.h>
#include <saha.h>
// #include <Map.h>
#include <Map_u32.h>
#include <Map_i32.h>
// #include <glad/gl.h>
#include <glad/glad.h>
#include "string8.h"

typedef struct njinTexture njinTexture;
struct njinTexture {
    u8 *data;
    i32 width;
    i32 height;
    i32 nchannels;
};

typedef enum njin_res_tex_ids njin_res_tex_ids;
enum njin_res_tex_ids {
    resource_tex_CragColor,
    resource_tex_CragColor2,
    resource_tex_CragSpec,
    resource_tex_stone,
    resource_tex_white,
    resource_tex_grey,
    resource_tex_black,
    resource_tex_blueish,
    resource_tex_blue,
    resource_tex_red,
    resource_tex_checker,
    resource_tex_checkerfloor,
    resource_tex_neo,
    resource_tex_gui_atlas,
    resource_tex_guts,
    resource_tex_taurus,
    resource_tex_landscape_mask,
    resource_tex_checkerSpec,
    resource_tex_angel,
    resource_tex_angel_alter,
    resource_tex_angelSpec,
    resource_tex_VampireDiff,
    resource_tex_VampireSpec,
    resource_tex_GanfaulDiff,
    resource_tex_GanfaulHumanDiff,
    resource_tex_GanfaulSpec,
    resource_tex_squabDiff,
    resource_tex_wall,
    resource_tex_column,
    resource_tex_slash,
    resource_tex_fx_sprite_shockwave,
    resource_gui_button_trait,
    resource_gui_button_attack,
    resource_gui_button_power,
    resource_gui_button_special,
    resource_gui_button_defense,
    resource_gui_button_ultimate,
    resource_gui_button_dash,
    resource_gui_button_interact,
    resource_tex_count
};
extern u32 njin_res_tex_array[resource_tex_count];

typedef enum njin_res_shader_id njin_res_shader_id;
enum njin_res_shader_id {
    resource_shader_fs_triangle,
    resource_shader_landscape,
    resource_shader_unlit,
    resource_shader_gui,
    resource_shader_imgui,
    resource_shader_debug,
    resource_shader_action,
    resource_shader_fx_sprite,
    resource_shader_fx_slash,
    resource_shader_light,
    resource_shader_skin,
    resource_shader_skin_enemy,
    resource_shader_skin_lambert,
    resource_shader_skinunlit,
    resource_shader_count 
};
typedef struct shops_shader shops_shader;
struct shops_shader {
    Map_i32 uniforms;
    const char *name;
    i32 id;
};
extern shops_shader njin_res_shader_array[resource_shader_count];

#define uniform_mvp_binding 0
typedef struct uniform_mvp uniform_mvp;
struct uniform_mvp {
    mat4s model;
    mat4s view;
    mat4s proj;
};
extern GLuint ubo_mvp;
void shops_uniform_mvp_bind(GLuint ubo_mvp, mat4s model, mat4s view, mat4s proj);

#define uniform_bones_binding 1
typedef struct uniform_bones uniform_bones;
struct uniform_bones {
    mat4s bones[100];
};
extern GLuint ubo_bones;
void shops_uniform_bones_bind(GLuint ubo_bones, const mat4s *bone_mats, i32 bone_count);

void shops_shader_compile_check(u32 shader, const char *shader_source);
void shops_shader_link_check(u32 shader, const char *shader_source);
u32 shops_shader_compile(const char* shader_source, GLenum shader_type, const char *shader_path);
u32 shops_shader_link(u32 vertex_shader, u32 fragment_shader, const char *shader_source);
void shops_shader_link_ubos(GLuint program);
void shops_shader_create(memops_arena *arena, i32 *out_shader_id, const char *vertex_shader_path, const char *fragment_shader_path);
i32 shops_shader_uniform_get(memops_arena *arena, shops_shader *shader, const char *uniform_name);
string8 shops_shader_preprocess(memops_arena *arena, const char *source, const char *include_dir);

#ifdef COOK
#define shops_texture_process(texture, assetpath, texdataarray) \
    shops_texture_cook((texture), (assetpath)); \
    shops_texture_load_png((texture), (assetpath), (texdataarray));
#else
#define shops_texture_process(texture, assetpath, texdataarray) \
    shops_texture_load_png((texture), (assetpath), (texdataarray));
#endif
void shops_texture_cook(njinTexture *texture, char const *texturepath);
void shops_texture_create(u32 *texture, char *texture_path);
void shops_texture_load(njinTexture *texture, char const *texturepath, u32 *textureid);
void shops_texture_load_png(njinTexture *texture, char const *texturepath, u32 *textureid);
void shops_texture_load_png_mask(njinTexture *texture, char const *texturepath, u32 *textureid);
void shops_texture_deinitialize(u32 *textureid);
bool shops_texture_validate(char const *texturepath);
