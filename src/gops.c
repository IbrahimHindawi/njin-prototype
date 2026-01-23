#include "gops.h"
#include "Array_shops_shader.h"
#include "Array_f32.h"
#include "saha.h"
#include <stdio.h>

// investigate this
// extern Animation AnimationDataArray[6];
// todo(ibrahim): investigate this array
extern sops_mesh MeshDataArray[12];

//-------------------------------------------------------------------------
// entities
//-------------------------------------------------------------------------
i32 gops_entity_data_add(gops_entity_data *entity_data) {
    i32 old = entity_data->entity_length;
    entity_data->entity_length += 1;
    // debug break if above max cap
    // assert(entity_data->entity_length < entity_data->entity_border);
    if(entity_data->entity_length > entity_data->entity_border) {
        printf("Assertion Failed: entity_length > entity_border!\n");
        __debugbreak();
    }
    return old;
}

//-------------------------------------------------------------------------
// components
//-------------------------------------------------------------------------
gops_attribute_component gops_attribute_component_allocate(memops_arena *arena, usize max_capacity) {
    return (gops_attribute_component) {
        .health = Array_f32_reserve(arena, max_capacity),
        .maxhealth = Array_f32_reserve(arena, max_capacity),
        .damage = Array_f32_reserve(arena, max_capacity),
        .alive = Array_i8_reserve(arena, max_capacity),
    };
}

gops_gfx_component gops_gfx_component_allocate(memops_arena *arena, usize max_capacity) {
    gops_gfx_component gfx_component = {
        .models = Array_mat4s_reserve(arena, max_capacity),
        .positions = Array_vec4s_reserve(arena, max_capacity),
        .rotations = Array_vec4s_reserve(arena, max_capacity),
        .scales = Array_vec4s_reserve(arena, max_capacity),
        .bounding_radii = Array_f32_reserve(arena, max_capacity),
        .vaos = Array_u32_reserve(arena, max_capacity),
        .idxcounts = Array_u32_reserve(arena, max_capacity),
        .shaders = Array_shops_shader_reserve(arena, max_capacity),
        .textures = Array_u32_reserve(arena, max_capacity),
    };
    return gfx_component;
}

gops_gfx_landscape_component gops_gfx_landscape_component_allocate(memops_arena *arena, usize max_capacity) {
    gops_gfx_landscape_component gfx_component = {
        .models = Array_mat4s_reserve(arena, max_capacity),
        .positions = Array_vec4s_reserve(arena, max_capacity),
        .rotations = Array_vec4s_reserve(arena, max_capacity),
        .scales = Array_vec4s_reserve(arena, max_capacity),
        .bounding_radii = Array_f32_reserve(arena, max_capacity),
        .vaos = Array_u32_reserve(arena, max_capacity),
        .idxcounts = Array_u32_reserve(arena, max_capacity),
        .shaders = Array_shops_shader_reserve(arena, max_capacity),
        .textures_0 = Array_u32_reserve(arena, max_capacity),
        .textures_1 = Array_u32_reserve(arena, max_capacity),
        .textures_2 = Array_u32_reserve(arena, max_capacity),
        .textures_mask = Array_u32_reserve(arena, max_capacity),
    };
    return gfx_component;
}

i32 gops_gfx_component_initialize(gops_entity_data *entity_data, gops_gfx_component *gfx_component, vec4s pos, vec4s rot, vec4s scale, f32 bounding_radius, i32 mesh, i32 shader, i32 tex) {
    i32 entityid = gops_entity_data_add(entity_data);
    gfx_component->vaos.data[entityid] = MeshDataArray[mesh].vao;
    gfx_component->idxcounts.data[entityid] = MeshDataArray[mesh].indices_count;
    gfx_component->shaders.data[entityid] = ShaderDataArray[shader];
    gfx_component->textures.data[entityid] = TexDataArray[tex];
    gfx_component->positions.data[entityid] = pos; 
    gfx_component->rotations.data[entityid] = rot; 
    gfx_component->scales.data[entityid] = scale; 
    gfx_component->bounding_radii.data[entityid] = bounding_radius;
    return entityid;
}

gops_gfx_skin_component gops_gfx_skin_component_allocate(memops_arena *arena, usize max_capacity) {
    gops_gfx_skin_component gfx_skin_component = {
        .modelskins = Array_sops_model_skin_reserve(arena, max_capacity),
        .models = Array_mat4s_reserve(arena, max_capacity),
        .positions = Array_vec4s_reserve(arena, max_capacity),
        .rotations = Array_vec4s_reserve(arena, max_capacity),
        .scales = Array_vec4s_reserve(arena, max_capacity),
        .shaders = Array_shops_shader_reserve(arena, max_capacity),
        .textures = Array_u32_reserve(arena, max_capacity),
        .skinnedmeshid = Array_u32_reserve(arena, max_capacity),
    };
    return gfx_skin_component;
}

// game
gops_game_component gops_game_component_allocate(memops_arena *arena, usize max_capacity) {
    gops_game_component game_component = {
        .positions = Array_vec4s_reserve(arena, max_capacity), 
        .velocities = Array_vec4s_reserve(arena, max_capacity), 
        .rotations = Array_vec4s_reserve(arena, max_capacity),
        .scales = Array_vec4s_reserve(arena, max_capacity),
        .speeds = Array_f32_reserve(arena, max_capacity),
        .shapes = Array_u32_reserve(arena, max_capacity),
    };
    return game_component;
}

// actionstatefragment
gops_action_component_fragment gops_action_component_fragment_initialize(sops_animation animation, bool can_move, bool can_rotate, gops_damage_type damage_type) {
    gops_action_component_fragment actionstatefragment = {
        .animation_clip = animation,
        .animation_cliptime = animation.duration,
        .animation_clipframetime = animation.duration / animation.ticks_per_second,
        .can_move = can_move,
        .can_rotate = can_rotate,
        .damage_type = damage_type,
    };
    return actionstatefragment;
}

// actionstate
gops_action_component gops_action_component_allocate(memops_arena *arena, usize max_capacity) {
    gops_action_component actionstate = {
        .action_stimulus = Array_gops_action_reserve(arena, max_capacity),
        .action_in_flight = Array_gops_action_reserve(arena, max_capacity),
        .action_actuated = Array_bool_reserve(arena, max_capacity),

        .action_time = Array_f32_reserve(arena, max_capacity),
        .action_reset = Array_f32_reserve(arena, max_capacity),

        .action_main_cooldown = Array_f32_reserve(arena, max_capacity),
        .action_special_cooldown = Array_f32_reserve(arena, max_capacity),
        .action_defense_cooldown = Array_f32_reserve(arena, max_capacity),
        .action_dash_cooldown = Array_f32_reserve(arena, max_capacity),
        .action_power_cooldown = Array_f32_reserve(arena, max_capacity),
        .action_trait_cooldown = Array_f32_reserve(arena, max_capacity),
        .action_ultimate_cooldown = Array_f32_reserve(arena, max_capacity),
        .action_interact_cooldown = Array_f32_reserve(arena, max_capacity),
        // .actioncountcooldown = Array_f32_reserve(arena, max_capacity),

        .animation_time = Array_f32_reserve(arena, max_capacity),
        .animation_reset = Array_f32_reserve(arena, max_capacity),

        .can_move = Array_bool_reserve(arena, max_capacity),
        .can_rotate = Array_bool_reserve(arena, max_capacity),

        .animators = Array_sops_animator_reserve(arena, max_capacity),
        .anim_state_initialized = Array_gops_state_reserve(arena, max_capacity),
        .anim_states = Array_gops_state_reserve(arena, max_capacity),
        .action_states = Array_gops_action_reserve(arena, max_capacity),
        .action_component_payloads = Array_gops_action_component_payload_reserve(arena, max_capacity),
    };
    // optimize: make 1d array
    for (i32 i = 0; i < max_capacity; ++i) {
        actionstate.action_component_payloads.data[i].action_state_fragments = Array_gops_action_component_fragment_reserve(arena, ActionCount);
    }
    return actionstate;
}

void gops_action_component_integrate(i32 entityid, gops_action_component *actionstate, gops_action action) {
    actionstate->animators.data[entityid].current_animation = &actionstate->action_component_payloads.data[entityid].action_state_fragments.data[action].animation_clip;
    actionstate->animators.data[entityid].current_animation_time = actionstate->action_component_payloads.data[entityid].action_state_fragments.data[action].animation_cliptime;
    actionstate->animation_reset.data[entityid] = actionstate->action_component_payloads.data[entityid].action_state_fragments.data[action].animation_clipframetime;
    actionstate->action_reset.data[entityid] = actionstate->action_component_payloads.data[entityid].action_state_fragments.data[action].animation_clipframetime * .5f;
    actionstate->can_move.data[entityid] = actionstate->action_component_payloads.data[entityid].action_state_fragments.data[action].can_move;
    actionstate->can_rotate.data[entityid] = actionstate->action_component_payloads.data[entityid].action_state_fragments.data[action].can_rotate;
}

// debugstate
gops_debug_component gops_debug_component_allocate(memops_arena *arena, usize max_capacity) {
    gops_debug_component debugstate = {
        .models = Array_mat4s_reserve(arena, max_capacity),
        .vaos = Array_u32_reserve(arena, max_capacity),
        .idxcounts = Array_u32_reserve(arena, max_capacity),
        .shaders = Array_shops_shader_reserve(arena, max_capacity),
        .textures = Array_u32_reserve(arena, max_capacity),
    };
    return debugstate;
}

gops_gui_bars_component gops_gui_bars_component_allocate(memops_arena *arena, usize max_capacity) {
    gops_gui_bars_component guibarsstate = {
        .models = Array_mat4s_reserve(arena, max_capacity),
        .textures = Array_u32_reserve(arena, max_capacity),
    };
    return guibarsstate;
}

gops_gui_buttons_component gops_gui_buttons_component_allocate(memops_arena *arena, usize max_capacity) {
    gops_gui_buttons_component gui_button_state = {
        .models = Array_mat4s_reserve(arena, max_capacity),
        .textures = Array_u32_reserve(arena, max_capacity),
    };
    return gui_button_state;
}
//-------------------------------------------------------------------------
// archetypes
//-------------------------------------------------------------------------
gops_archetype_ground *gops_archetype_ground_allocate(memops_arena *arena, usize max_capacity) {
    gops_archetype_ground *archetype_ground = memops_arena_push_struct(arena, gops_archetype_ground);
    archetype_ground->entity_data.entity_length = 0;
    archetype_ground->entity_data.entity_border = max_capacity;
    archetype_ground->gfx_component = gops_gfx_component_allocate(arena, max_capacity);
    return archetype_ground;
}

gops_archetype_landscape *gops_archetype_landscape_allocate(memops_arena *arena, usize max_capacity) {
    gops_archetype_landscape *archetype_landscape = memops_arena_push_struct(arena, gops_archetype_landscape);
    archetype_landscape->entity_data.entity_length = 0;
    archetype_landscape->entity_data.entity_border = max_capacity;
    archetype_landscape->gfx_landscape_component = gops_gfx_landscape_component_allocate(arena, max_capacity);
    return archetype_landscape;
}

gops_archetype_light *gops_archetype_light_allocate(memops_arena *arena, usize max_capacity) {
    gops_archetype_light *archetype_light = memops_arena_push_struct(arena, gops_archetype_light);
    archetype_light->entity_data.entity_length = 0;
    archetype_light->entity_data.entity_border = max_capacity;
    archetype_light->gfx_component = gops_gfx_component_allocate(arena, max_capacity);
    return archetype_light;
}

// staticarchetype
gops_archetype_static *gops_archetype_static_allocate(memops_arena *arena, usize max_capacity) {
    gops_archetype_static *archetype_static = memops_arena_push_struct(arena, gops_archetype_static);
    archetype_static->entity_data.entity_length = 0;
    archetype_static->entity_data.entity_border = max_capacity;
    archetype_static->game_component = gops_game_component_allocate(arena, max_capacity);
    archetype_static->gfx_component = gops_gfx_component_allocate(arena, max_capacity);
    archetype_static->dbgstate = gops_debug_component_allocate(arena, max_capacity);
    return archetype_static;
}

// dynamicarchetype
gops_archetype_dynamic *gops_archetype_dynamic_allocate(memops_arena *arena, usize max_capacity) {
    gops_archetype_dynamic *dynamic_archetype = memops_arena_push_struct(arena, gops_archetype_dynamic);
    dynamic_archetype->entity_data.entity_length = 0;
    dynamic_archetype->entity_data.entity_border = max_capacity;
    dynamic_archetype->game_component = gops_game_component_allocate(arena, max_capacity);
    dynamic_archetype->gfx_skin_component = gops_gfx_skin_component_allocate(arena, max_capacity);
    dynamic_archetype->attribstate = gops_attribute_component_allocate(arena, max_capacity);
    dynamic_archetype->dbgstate = gops_debug_component_allocate(arena, max_capacity);
    dynamic_archetype->actionstate = gops_action_component_allocate(arena, max_capacity);
    return dynamic_archetype;
}

// guibars archetype
gops_archetype_gui_bars *gops_archetype_gui_bars_allocate(memops_arena *arena, usize max_capacity) {
    gops_archetype_gui_bars *gui_bars_archetype = memops_arena_push_struct(arena, gops_archetype_gui_bars);
    gui_bars_archetype->entity_data.entity_length = 0;
    gui_bars_archetype->entity_data.entity_border = max_capacity;
    gui_bars_archetype->guibarsstate = gops_gui_bars_component_allocate(arena, max_capacity);
    return gui_bars_archetype;
}

// guibuttons archetype
gops_archetype_gui_buttons *gops_archetype_gui_buttons_allocate(memops_arena *arena, usize max_capacity) {
    gops_archetype_gui_buttons *gui_buttons_archetype = memops_arena_push_struct(arena, gops_archetype_gui_buttons);
    gui_buttons_archetype->entity_data.entity_length = 0;
    gui_buttons_archetype->entity_data.entity_border = max_capacity;
    gui_buttons_archetype->gui_buttons_state = gops_gui_buttons_component_allocate(arena, max_capacity);
    return gui_buttons_archetype;
}

gops_archetype_sprite *gops_archetype_sprite_allocate(memops_arena *arena, usize max_capacity) {
    gops_archetype_sprite *sprite_archetype = memops_arena_push_struct(arena, gops_archetype_sprite);
    sprite_archetype->entity_data.entity_length = 0;
    sprite_archetype->entity_data.entity_border = max_capacity;
    sprite_archetype->models = Array_mat4s_reserve(arena, max_capacity);
    sprite_archetype->textures = Array_u32_reserve(arena, max_capacity);
    sprite_archetype->is_active = Array_bool_reserve(arena, max_capacity);
    sprite_archetype->frame_indices = Array_i32_reserve(arena, max_capacity);
    sprite_archetype->vaos = Array_u32_reserve(arena, max_capacity);
    sprite_archetype->idxcounts = Array_u32_reserve(arena, max_capacity);
    sprite_archetype->shaders = Array_shops_shader_reserve(arena, max_capacity);
    return sprite_archetype;
}

gops_archetype_slash *gops_archetype_slash_allocate(memops_arena *arena, usize max_capacity) {
    gops_archetype_slash *slash_archetype = memops_arena_push_struct(arena, gops_archetype_slash);
    slash_archetype->entity_data.entity_length = 0;
    slash_archetype->entity_data.entity_border = max_capacity;
    slash_archetype->models = Array_mat4s_reserve(arena, max_capacity);
    slash_archetype->textures = Array_u32_reserve(arena, max_capacity);
    slash_archetype->is_active = Array_bool_reserve(arena, max_capacity);
    slash_archetype->shaders = Array_shops_shader_reserve(arena, max_capacity);
    slash_archetype->vaos = Array_u32_reserve(arena, max_capacity);
    slash_archetype->idxcounts = Array_u32_reserve(arena, max_capacity);
    slash_archetype->frame_ranges = Array_vec2s_reserve(arena, max_capacity);
    slash_archetype->frame_elapsed_times = Array_f32_reserve(arena, max_capacity);
    return slash_archetype;
}

void gops_archetype_gui_buttons_copy_data_to_gpu(gops_archetype_dynamic *dynamicarchetype, f32 *gpubuffer, i32 gpubufferlen) {
    i32 const heroid = 0;
    // for (i32 i = 0; i < gpubufferlen; ++i) { }
    gpubuffer[0] = dynamicarchetype->actionstate.action_trait_cooldown.data[heroid];
    gpubuffer[1] = dynamicarchetype->actionstate.action_main_cooldown.data[heroid];
    gpubuffer[2] = dynamicarchetype->actionstate.action_power_cooldown.data[heroid];
    gpubuffer[3] = dynamicarchetype->actionstate.action_special_cooldown.data[heroid];
    gpubuffer[4] = dynamicarchetype->actionstate.action_defense_cooldown.data[heroid];
    gpubuffer[5] = dynamicarchetype->actionstate.action_ultimate_cooldown.data[heroid];
    gpubuffer[6] = dynamicarchetype->actionstate.action_dash_cooldown.data[heroid];
    gpubuffer[7] = dynamicarchetype->actionstate.action_interact_cooldown.data[heroid];
}
