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

typedef enum ResourceTextureId ResourceTextureId;
enum ResourceTextureId {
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
    resource_tex_guts,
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
u32 TexDataArray[resource_tex_count];

typedef enum ResourceShaderId ResourceShaderId;
enum ResourceShaderId {
    resource_shader_fs_triangle,
    resource_shader_landscape,
    resource_shader_unlit,
    resource_shader_gui,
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
typedef struct Shader Shader;
struct Shader {
    Map_i32 uniforms;
    const char *name;
    i32 id;
};
Shader ShaderDataArray[resource_shader_count];

#define uniform_mvp_binding 0
typedef struct uniform_mvp uniform_mvp;
struct uniform_mvp {
    mat4s model;
    mat4s view;
    mat4s proj;
};
GLuint ubo_mvp;
void uniform_mvp_bind(GLuint ubo_mvp, mat4s model, mat4s view, mat4s proj);

#define uniform_bones_binding 1
typedef struct uniform_bones uniform_bones;
struct uniform_bones {
    mat4s bones[100];
};
GLuint ubo_bones;
void uniform_bones_bind(GLuint ubo_bones, const mat4s *bone_mats, i32 bone_count);

void shader_compile_check(u32 shader, const char *shader_source);
void shader_link_check(u32 shader, const char *shader_source);
u32 shader_compile(const char* shader_source, GLenum shader_type, const char *shader_path);
u32 shader_link(u32 vertex_shader, u32 fragment_shader, const char *shader_source);
void shader_link_ubos(GLuint program);
void shader_create(Arena *arena, i32 *out_shader_id, const char *vertex_shader_path, const char *fragment_shader_path);
i32 shader_uniform_get(Arena *arena, Shader *shader, const char *uniform_name);
string8 shader_preprocess(Arena *arena, const char *source, const char *include_dir);

#ifdef COOK
#define textureProcess(texture, assetpath, texdataarray) \
    textureCook((texture), (assetpath)); \
    textureLoadPNG((texture), (assetpath), (texdataarray));
#else
#define textureProcess(texture, assetpath, texdataarray) \
    textureLoadPNG((texture), (assetpath), (texdataarray));
#endif
void textureCook(njinTexture *texture, char const *texturepath);
void textureCreate(u32 *texture, char *texture_path);
void textureLoad(njinTexture *texture, char const *texturepath, u32 *textureid);
void textureLoadPNG(njinTexture *texture, char const *texturepath, u32 *textureid);
void textureLoadPNGmask(njinTexture *texture, char const *texturepath, u32 *textureid);
bool textureValidate(char const *texturepath);
