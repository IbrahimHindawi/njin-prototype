#pragma once

#include <Array.h>
#include <cglm/struct.h>
#include "sops.h"
#include <saha.h>
#include "shops.h"

typedef struct njin_memory njin_memory;

#include "njin_globals.h"

//-------------------------------------------------------------------------
// entities
//-------------------------------------------------------------------------
typedef struct gops_entity_data gops_entity_data;
struct gops_entity_data {
    i32 entity_length;
    i32 entity_border;
};
i32 gops_entity_data_add(gops_entity_data *entity_data);

//-------------------------------------------------------------------------
// components
//-------------------------------------------------------------------------
typedef struct gops_attribute_component gops_attribute_component;
struct gops_attribute_component {
    Array_f32 health;
    Array_f32 maxhealth;
    Array_f32 damage;
    Array_i8 alive;
};
gops_attribute_component gops_attribute_component_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_gfx_component gops_gfx_component;
struct gops_gfx_component {
    Array_mat4s models;
    Array_vec4s positions;
    Array_vec4s rotations;
    Array_vec4s scales;
    Array_f32 bounding_radii;
    // Array_vec4s colors;
    Array_u32 vaos;
    Array_u32 idxcounts;
    Array_shops_shader shaders;
    Array_u32 textures;
};
gops_gfx_component gops_gfx_component_allocate(memops_arena *arena, usize max_capacity);
i32 gops_gfx_component_initialize(gops_entity_data *entity_data, gops_gfx_component *gfx_component, vec4s pos, vec4s rot, vec4s scale, f32 bounding_radius, i32 mesh, i32 shader, i32 tex);

typedef struct gops_gfx_landscape_component gops_gfx_landscape_component;
struct gops_gfx_landscape_component {
    Array_mat4s models;
    Array_vec4s positions;
    Array_vec4s rotations;
    Array_vec4s scales;
    Array_f32 bounding_radii;
    // Array_vec4s colors;
    Array_u32 vaos;
    Array_u32 idxcounts;
    Array_shops_shader shaders;
    Array_u32 textures_0;
    Array_u32 textures_1;
    Array_u32 textures_2;
    Array_u32 textures_mask;
};
gops_gfx_landscape_component gops_gfx_landscape_component_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_gfx_skin_component gops_gfx_skin_component;
struct gops_gfx_skin_component {
    Array_sops_model_skin modelskins;
    Array_mat4s models;
    Array_vec4s positions;
    Array_vec4s rotations;
    Array_vec4s scales;
    Array_shops_shader shaders;
    Array_u32 textures;
    Array_u32 skinnedmeshid;
};
gops_gfx_skin_component gops_gfx_skin_component_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_game_component gops_game_component;
struct gops_game_component {
    Array_vec4s positions;
    Array_vec4s velocities;
    Array_vec4s rotations;
    Array_vec4s scales;
    Array_f32 speeds;
    Array_u32 shapes;
};
gops_game_component gops_game_component_allocate(memops_arena *arena, usize max_capacity);

// structdef(InputState) {
//     Array_bool attack;
//     Array_vec4s movement;
// };

typedef enum gops_action gops_action;
enum gops_action {
    ActionNone,
    ActionMain,
    ActionSpecial,
    ActionDefense,
    ActionDash,
    ActionPower,
    ActionTrait,
    ActionUltimate,
    ActionInteract,
    ActionCount,
};

typedef enum gops_state gops_state;
enum gops_state {
    StateIdle,
    StateRun,
    StateAction,
    StateCount,
};

typedef enum gops_damage_type gops_damage_type;
enum gops_damage_type {
    DamageNone,
    DamagePierce,
    DamageCleave,
    DamageRadial,
    DamageCount,
};

typedef struct gops_action_component_fragment gops_action_component_fragment;
struct gops_action_component_fragment {
    sops_animation animation_clip;
    f32 animation_cliptime;
    f32 animation_clipframetime;
    // f32 cooldown;
    // f32 cooldownreset;
    bool can_move;
    bool can_rotate;
    // bool can_dash;
    gops_damage_type damage_type;
};
gops_action_component_fragment gops_action_component_fragment_initialize(sops_animation animation, bool can_move, bool can_rotate, gops_damage_type damage_type);

// typedef gops_action_component_fragment gops_action_component_payload[ActionCount];
// optimize: make 1d array
typedef struct gops_action_component_payload gops_action_component_payload;
struct gops_action_component_payload {
    Array_gops_action_component_fragment action_state_fragments;
};

typedef struct gops_action_component gops_action_component;
struct gops_action_component {
    Array_gops_action action_stimulus; // system
    Array_gops_action action_in_flight; // system
    Array_bool action_actuated; // system

    Array_f32 action_time; // system
    Array_f32 action_reset; // user

    Array_f32 action_main_cooldown;
    Array_f32 action_special_cooldown;
    Array_f32 action_defense_cooldown;
    Array_f32 action_dash_cooldown;
    Array_f32 action_power_cooldown;
    Array_f32 action_trait_cooldown;
    Array_f32 action_ultimate_cooldown;
    Array_f32 action_interact_cooldown;
    // Array_f32 actioncountcooldown;

    Array_f32 animation_time; // system
    Array_f32 animation_reset; // user

    Array_bool can_move; // user
    Array_bool can_rotate; // user

    Array_sops_animator animators; // user -> current_animation & currentanimation_time
    Array_gops_state anim_state_initialized; // system
    Array_gops_state anim_states; // system
    Array_gops_action action_states; // system

    Array_gops_action_component_payload action_component_payloads;
};
gops_action_component gops_action_component_allocate(memops_arena *arena, usize max_capacity);
void gops_action_component_integrate(i32 entityid, gops_action_component *actionstate, gops_action action);

typedef struct gops_debug_component gops_debug_component;
struct gops_debug_component {
    Array_mat4s models;
    Array_u32 vaos;
    Array_u32 idxcounts;
    Array_shops_shader shaders;
    Array_u32 textures;
};
gops_debug_component gops_debug_component_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_gui_bars_component gops_gui_bars_component;
struct gops_gui_bars_component {
    Array_mat4s models;
    Array_u32 textures;
};
gops_gui_bars_component gops_gui_bars_component_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_gui_buttons_component gops_gui_buttons_component;
struct gops_gui_buttons_component {
    Array_mat4s models;
    Array_u32 textures;
};
gops_gui_buttons_component gops_gui_buttons_component_allocate(memops_arena *arena, usize max_capacity);

//-------------------------------------------------------------------------
// archetypes
//-------------------------------------------------------------------------
typedef struct gops_archetype_ground gops_archetype_ground;
struct gops_archetype_ground {
    gops_gfx_component gfx_component;
    gops_entity_data entity_data;
};
gops_archetype_ground *gops_archetype_ground_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_archetype_landscape gops_archetype_landscape;
struct gops_archetype_landscape {
    gops_gfx_landscape_component gfx_landscape_component;
    gops_entity_data entity_data;
};
gops_archetype_landscape *gops_archetype_landscape_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_archetype_light gops_archetype_light;
struct gops_archetype_light {
    gops_gfx_component gfx_component;
    gops_entity_data entity_data;
};
gops_archetype_light *gops_archetype_light_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_archetype_static gops_archetype_static;
struct gops_archetype_static {
    gops_game_component game_component;
    gops_gfx_component gfx_component;
    gops_debug_component dbgstate;
    gops_entity_data entity_data;
};
gops_archetype_static *gops_archetype_static_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_archetype_dynamic gops_archetype_dynamic;
struct gops_archetype_dynamic {
    gops_game_component game_component;
    // gops_gfx_component gfx_component;
    gops_gfx_skin_component gfx_skin_component;
    gops_attribute_component attribstate;
    gops_debug_component dbgstate;
    gops_action_component actionstate;
    // AiState *ai_state;
    gops_entity_data entity_data;
};
gops_archetype_dynamic *gops_archetype_dynamic_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_archetype_gui_bars gops_archetype_gui_bars;
struct gops_archetype_gui_bars {
    gops_gui_bars_component guibarsstate;
    gops_entity_data entity_data;
};
gops_archetype_gui_bars *gops_archetype_gui_bars_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_archetype_gui_buttons gops_archetype_gui_buttons;
struct gops_archetype_gui_buttons {
    gops_gui_buttons_component gui_buttons_state;
    gops_entity_data entity_data;
};
gops_archetype_gui_buttons *gops_archetype_gui_buttons_allocate(memops_arena *arena, usize max_capacity);
void gops_archetype_gui_buttons_copy_data_to_gpu(gops_archetype_dynamic *dynamicarchetype, f32 *gpubuffer, i32 gpubufferlen);

typedef struct gops_archetype_sprite gops_archetype_sprite;
struct gops_archetype_sprite {
    Array_mat4s models;
    Array_u32 textures;
    Array_bool is_active;
    Array_i32 frame_indices;
    Array_shops_shader shaders;
    Array_u32 vaos;
    Array_u32 idxcounts;
    gops_entity_data entity_data;
};
gops_archetype_sprite *gops_archetype_sprite_allocate(memops_arena *arena, usize max_capacity);

typedef struct gops_archetype_slash gops_archetype_slash;
struct gops_archetype_slash {
    Array_mat4s models;
    Array_u32 textures;
    Array_bool is_active;
    Array_shops_shader shaders;
    Array_u32 vaos;
    Array_u32 idxcounts;
    Array_vec2s frame_ranges;
    Array_f32 frame_elapsed_times;
    gops_entity_data entity_data;
};
gops_archetype_slash *gops_archetype_slash_allocate(memops_arena *arena, usize max_capacity);
void gops_archetype_slash_setup(gops_archetype_slash *archetype_slash, i32 const index, njin_res_mesh_id const resource_mesh_id, njin_res_shader_id const resource_shader_id, njin_res_tex_ids const resource_texture_id, vec2s const frame_ranges);

typedef struct gops_world gops_world;
struct gops_world {
    gops_archetype_dynamic *archetype_dynamic;
    gops_archetype_static *archetype_static;
    gops_archetype_ground *archetype_ground;
    gops_archetype_landscape *archetype_landscape;
    gops_archetype_light *archetype_light;
    gops_archetype_gui_bars *archetype_guibars;
    gops_archetype_gui_buttons *archetype_guibuttons;
    gops_archetype_sprite *archetype_sprite;
    gops_archetype_slash *archetype_slash;
};

void gops_world_load(njin_memory *memory, gops_world *world, u64 id);
void gops_world_reload(njin_memory *memory, gops_world *world, u64 id);
void gops_world_unload(njin_memory *memory, gops_world *world);

i32 gops_count_lines(const char *data, usize len);

void gops_archetype_static_allocate_from_file(memops_arena *arena, gops_world *world, const char *level_name);
void gops_archetype_static_initialize(memops_arena *arena, gops_world *world, const char *level_name);

void gops_archetype_landscape_allocate_from_file(memops_arena *arena, gops_world *world, const char *level_name);
void gops_archetype_landscape_initialize(memops_arena *arena, gops_world *world, const char *level_name);

void gops_archetype_ground_allocate_from_file(memops_arena *arena, gops_world *world, const char *level_name);
void gops_archetype_ground_initialize(memops_arena *arena, gops_world *world, const char *level_name);

void gops_archetype_dynamic_allocate_from_file(memops_arena *arena, gops_world *world, const char *level_enemy_name);
void gops_archetype_dynamic_initialize(njin_memory *memory, gops_world *world, const char *level_enemy_name);

void gops_archetype_dynamic_enemy_initialize(gops_world *world);
void gops_archetype_dynamic_hero_initialize(gops_world *world);
void gops_archetype_dynamic_enemy_initialize_from_file(njin_memory *memory, gops_world *world, const char *level_file);
void gops_archetype_dynamic_enemy_initialize_position_rectangular(gops_world *world);

