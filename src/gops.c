#include "gops.h"
#include "Array_shops_shader.h"
#include "Array_f32.h"
#include "saha.h"

#include "njin.h"
#include "string8.h"
#include "string8slice.h"
#include "string8slice_containers.h"
#include "strops.h"
#include <string.h>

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
    gfx_component->vaos.data[entityid] = njin_res_mesh_array[mesh].vao;
    gfx_component->idxcounts.data[entityid] = njin_res_mesh_array[mesh].indices_count;
    gfx_component->shaders.data[entityid] = njin_res_shader_array[shader];
    gfx_component->textures.data[entityid] = njin_res_tex_array[tex];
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

void gops_archetype_slash_setup(gops_archetype_slash *archetype_slash, i32 const index, njin_res_mesh_id const resource_mesh_id, njin_res_shader_id const resource_shader_id, njin_res_tex_ids const resource_texture_id, vec2s const frame_ranges) {
    archetype_slash->vaos.data[index] = njin_res_mesh_array[resource_mesh_id].vao;
    archetype_slash->idxcounts.data[index] = njin_res_mesh_array[resource_mesh_id].indices_count;
    archetype_slash->shaders.data[index] = njin_res_shader_array[resource_shader_id];
    archetype_slash->textures.data[index] = njin_res_tex_array[resource_texture_id];
    archetype_slash->models.data[index] = glms_mat4_identity();
    // world.archetype_slash->is_active.data[index] = true;
    archetype_slash->frame_ranges.data[index] = frame_ranges;
}

void gops_world_load(njin_memory *memory, gops_world *world, u64 id) {
    char world_id_string_buffer[256];
    i32 world_id_string_buffer_len = itos(id, world_id_string_buffer);
    {
    memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
        string8 level_name = string8_from_cstr(&memory->transient, "resources/levels/static.");
        string8_append_cstr(&memory->transient, &level_name, world_id_string_buffer);
        string8_append_cstr(&memory->transient, &level_name, ".csv");
        gops_archetype_static_allocate_from_file(&memory->world, world, (char *)level_name.data);
        gops_archetype_static_initialize(&memory->world, world, (char *)level_name.data);
    memops_arena_temp_end(arena_temp);
    }
    {
    memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
        string8 level_name = string8_from_cstr(&memory->transient, "resources/levels/ground.");
        string8_append_cstr(&memory->transient, &level_name, world_id_string_buffer);
        string8_append_cstr(&memory->transient, &level_name, ".csv");
        gops_archetype_ground_allocate_from_file(&memory->world, world, (char *)level_name.data);
        gops_archetype_ground_initialize(&memory->world, world, (char *)level_name.data);
    memops_arena_temp_end(arena_temp);
    }
    {
    memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
        string8 level_name = string8_from_cstr(&memory->transient, "resources/levels/landscape.");
        string8_append_cstr(&memory->transient, &level_name, world_id_string_buffer);
        string8_append_cstr(&memory->transient, &level_name, ".csv");
        gops_archetype_landscape_allocate_from_file(&memory->world, world, (char *)level_name.data);
        gops_archetype_landscape_initialize(&memory->world, world, (char *)level_name.data);
    memops_arena_temp_end(arena_temp);
    }
    {
    memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
        string8 level_name = string8_from_cstr(&memory->transient, "resources/levels/enemy.");
        string8_append_cstr(&memory->transient, &level_name, world_id_string_buffer);
        string8_append_cstr(&memory->transient, &level_name, ".csv");
        gops_archetype_dynamic_allocate_from_file(&memory->world, world, (char *)level_name.data);
        gops_archetype_dynamic_initialize(memory, world, (char *)level_name.data);
    memops_arena_temp_end(arena_temp);
    }
}

void gops_world_reload(njin_memory *memory, gops_world *world, u64 id) {
    char world_id_string_buffer[256];
    i32 world_id_string_buffer_len = itos(id, world_id_string_buffer);
    {
    memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
        string8 level_name = string8_from_cstr(&memory->transient, "resources/levels/static.");
        string8_append_cstr(&memory->transient, &level_name, world_id_string_buffer);
        string8_append_cstr(&memory->transient, &level_name, ".csv");
        gops_archetype_static_initialize(&memory->world, world, (char *)level_name.data);
    memops_arena_temp_end(arena_temp);
    }
    {
    memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
        string8 level_name = string8_from_cstr(&memory->transient, "resources/levels/ground.");
        string8_append_cstr(&memory->transient, &level_name, world_id_string_buffer);
        string8_append_cstr(&memory->transient, &level_name, ".csv");
        gops_archetype_ground_initialize(&memory->world, world, (char *)level_name.data);
    memops_arena_temp_end(arena_temp);
    }
    {
    memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
        string8 level_name = string8_from_cstr(&memory->transient, "resources/levels/landscape.");
        string8_append_cstr(&memory->transient, &level_name, world_id_string_buffer);
        string8_append_cstr(&memory->transient, &level_name, ".csv");
        gops_archetype_landscape_initialize(&memory->world, world, (char *)level_name.data);
    memops_arena_temp_end(arena_temp);
    }
    {
    memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
        string8 level_name = string8_from_cstr(&memory->transient, "resources/levels/enemy.");
        string8_append_cstr(&memory->transient, &level_name, world_id_string_buffer);
        string8_append_cstr(&memory->transient, &level_name, ".csv");
        gops_archetype_dynamic_initialize(memory, world, (char *)level_name.data);
    memops_arena_temp_end(arena_temp);
    }
}

void gops_world_unload(njin_memory *memory, gops_world *world) {
    memops_arena *arena = &memory->world;
    memops_arena_clear(arena);
    memset(arena->base, 0, arena->used);
    memset(world, 0, sizeof(gops_world));
}

static i32 gops_count_lines(const char *data, usize len) {
    i32 count = 0;
    bool in_line = false;

    for (usize i = 0; i < len; ++i) {
        char c = data[i];
        if (c == '\n') {
            if (in_line) count++;
            in_line = false;
        } else if (c != ' ' && c != '\t' && c != '\r') {
            in_line = true;
        }
    }

    if (in_line) count++;
    return count;
}

void gops_archetype_static_allocate_from_file(memops_arena *arena, gops_world *world, const char *level_name) {
    string8 text = string8_read_file(arena, level_name);
    i32 archetype_static_alloc_max_capacity = gops_count_lines((char *)text.data, text.length);
    world->archetype_static = gops_archetype_static_allocate(arena, archetype_static_alloc_max_capacity);
}

void gops_archetype_static_initialize(memops_arena *arena, gops_world *world, const char *level_name) {
    world->archetype_static->entity_data.entity_length = 0;
    {
    memops_arena_temp outer = memops_arena_temp_begin(arena);

        string8 text = string8_read_file(arena, level_name);
        // printf("file contents = \n%s\n", text.data);
        Array_string8slice lines = string8slice_split_from_string8(arena, text, '\n');
        for (i32 i = 0; i < lines.length; i++) {
            // printf("[%d]:", i);
            // string8slice_print(lines.data[i]);
            Array_string8slice chunk = string8slice_split(arena, lines.data[i], ',');

            {
            memops_arena_temp inner = memops_arena_temp_begin(arena);

                char *name = string8slice_to_cstr_temp(arena, chunk.data[0]);
                f32 x = strtof(string8slice_to_cstr_temp(arena, chunk.data[1]), NULL);
                f32 y = strtof(string8slice_to_cstr_temp(arena, chunk.data[2]), NULL);
                f32 z = strtof(string8slice_to_cstr_temp(arena, chunk.data[3]), NULL);
                f32 rx = strtof(string8slice_to_cstr_temp(arena, chunk.data[4]), NULL);
                f32 ry = strtof(string8slice_to_cstr_temp(arena, chunk.data[5]), NULL);
                f32 rz = strtof(string8slice_to_cstr_temp(arena, chunk.data[6]), NULL);
                if (strcmp(name, "wall") == 0) {
                    i32 entityid = gops_entity_data_add(&world->archetype_static->entity_data);
                    world->archetype_static->game_component.positions.data[entityid] = (vec4s){x, y, z};
                    world->archetype_static->game_component.rotations.data[entityid] = (vec4s){rx, ry, rz};
                    world->archetype_static->game_component.scales.data[entityid] = (vec4s){1.f, 1.f, 1.f};
                    world->archetype_static->game_component.speeds.data[entityid] = .0f;
                    world->archetype_static->game_component.shapes.data[entityid] = shape_box;
                    world->archetype_static->dbgstate.vaos.data[entityid] = njin_res_mesh_array[resource_mesh_square].vao;
                    world->archetype_static->dbgstate.idxcounts.data[entityid] = njin_res_mesh_array[resource_mesh_square].indices_count;
                    world->archetype_static->dbgstate.shaders.data[entityid] = njin_res_shader_array[resource_shader_unlit];
                    world->archetype_static->dbgstate.textures.data[entityid] = njin_res_tex_array[resource_tex_white];
                    world->archetype_static->gfx_component.vaos.data[entityid] = njin_res_mesh_array[resource_mesh_wall].vao;
                    world->archetype_static->gfx_component.idxcounts.data[entityid] = njin_res_mesh_array[resource_mesh_wall].indices_count;
                    world->archetype_static->gfx_component.shaders.data[entityid] = njin_res_shader_array[resource_shader_light];
                    world->archetype_static->gfx_component.textures.data[entityid] = njin_res_tex_array[resource_tex_wall];
                    world->archetype_static->gfx_component.bounding_radii.data[entityid] = 3.f;
                } else if (strcmp(name, "angel") == 0) {
                    i32 entityid = gops_entity_data_add(&world->archetype_static->entity_data);
                    world->archetype_static->game_component.positions.data[entityid] = (vec4s){x, y, z};
                    world->archetype_static->game_component.scales.data[entityid] = (vec4s){1.f, 1.f, 1.f};
                    world->archetype_static->game_component.speeds.data[entityid] = .0f;
                    world->archetype_static->game_component.shapes.data[entityid] = shape_circle;
                    world->archetype_static->dbgstate.vaos.data[entityid] = njin_res_mesh_array[resource_mesh_circle].vao;
                    world->archetype_static->dbgstate.idxcounts.data[entityid] = njin_res_mesh_array[resource_mesh_circle].indices_count;
                    world->archetype_static->dbgstate.shaders.data[entityid] = njin_res_shader_array[resource_shader_unlit];
                    world->archetype_static->dbgstate.textures.data[entityid] = njin_res_tex_array[resource_tex_white];
                    world->archetype_static->gfx_component.vaos.data[entityid] = njin_res_mesh_array[resource_mesh_angel].vao;
                    world->archetype_static->gfx_component.idxcounts.data[entityid] = njin_res_mesh_array[resource_mesh_angel].indices_count;
                    world->archetype_static->gfx_component.shaders.data[entityid] = njin_res_shader_array[resource_shader_light];
                    world->archetype_static->gfx_component.textures.data[entityid] = njin_res_tex_array[resource_tex_column];
                    world->archetype_static->gfx_component.bounding_radii.data[entityid] = 2.f;
                } else if (strcmp(name, "landscape") == 0) {
                    i32 entityid = gops_entity_data_add(&world->archetype_landscape->entity_data);
                    world->archetype_landscape->gfx_landscape_component.positions.data[entityid] = (vec4s){x, y, z};
                    world->archetype_landscape->gfx_landscape_component.rotations.data[entityid] = (vec4s){rx, ry, rz};
                    world->archetype_landscape->gfx_landscape_component.scales.data[entityid] = (vec4s){1.f, 1.f, 1.f};
                    world->archetype_landscape->gfx_landscape_component.bounding_radii.data[entityid] = 100.f;
                    world->archetype_landscape->gfx_landscape_component.shaders.data[entityid] = njin_res_shader_array[resource_shader_landscape];
                    world->archetype_landscape->gfx_landscape_component.textures_0.data[entityid] = njin_res_tex_array[resource_tex_checkerfloor];
                    world->archetype_landscape->gfx_landscape_component.textures_1.data[entityid] = njin_res_tex_array[resource_tex_stone];
                    world->archetype_landscape->gfx_landscape_component.textures_2.data[entityid] = njin_res_tex_array[resource_tex_stone];
                    world->archetype_landscape->gfx_landscape_component.textures_mask.data[entityid] = njin_res_tex_array[resource_tex_landscape_mask];
                    world->archetype_landscape->gfx_landscape_component.idxcounts.data[entityid] = njin_res_mesh_array[resource_mesh_landscape].indices_count;
                    world->archetype_landscape->gfx_landscape_component.vaos.data[entityid] = njin_res_mesh_array[resource_mesh_landscape].vao;
                } else {
                    printf("njin: levelparse: unknown type found\n");
                }
            memops_arena_temp_end(inner);
            }
        }
    memops_arena_temp_end(outer);
    }
}

void gops_archetype_ground_allocate_from_file(memops_arena *arena, gops_world *world, const char *level_name) {
    string8 text = string8_read_file(arena, level_name);
    i32 archetype_ground_alloc_max_capacity = gops_count_lines((char *)text.data, text.length);
    world->archetype_ground = gops_archetype_ground_allocate(arena, archetype_ground_alloc_max_capacity);
}

void gops_archetype_ground_initialize(memops_arena *arena, gops_world *world, const char *level_name) {
    world->archetype_ground->entity_data.entity_length = 0;
    {
    memops_arena_temp outer = memops_arena_temp_begin(arena);

        string8 text = string8_read_file(arena, level_name);
        // printf("file contents = \n%s\n", text.data);
        Array_string8slice lines = string8slice_split_from_string8(arena, text, '\n');
        for (i32 i = 0; i < lines.length; i++) {
            // printf("[%d]:", i);
            // string8slice_print(lines.data[i]);
            Array_string8slice chunk = string8slice_split(arena, lines.data[i], ',');

            {
            memops_arena_temp inner = memops_arena_temp_begin(arena);

                char *name = string8slice_to_cstr_temp(arena, chunk.data[0]);
                f32 x = strtof(string8slice_to_cstr_temp(arena, chunk.data[1]), NULL);
                f32 y = strtof(string8slice_to_cstr_temp(arena, chunk.data[2]), NULL);
                f32 z = strtof(string8slice_to_cstr_temp(arena, chunk.data[3]), NULL);
                f32 rx = strtof(string8slice_to_cstr_temp(arena, chunk.data[4]), NULL);
                f32 ry = strtof(string8slice_to_cstr_temp(arena, chunk.data[5]), NULL);
                f32 rz = strtof(string8slice_to_cstr_temp(arena, chunk.data[6]), NULL);
                if (strcmp(name, "column") == 0) {
                    i32 entityid = gops_entity_data_add(&world->archetype_ground->entity_data); 
                    // printf("entityid = %d\n", entityid);
                    world->archetype_ground->gfx_component.vaos.data[entityid] = njin_res_mesh_array[resource_mesh_column].vao; 
                    world->archetype_ground->gfx_component.idxcounts.data[entityid] = njin_res_mesh_array[resource_mesh_column].indices_count; 
                    world->archetype_ground->gfx_component.shaders.data[entityid] = njin_res_shader_array[resource_shader_light]; 
                    world->archetype_ground->gfx_component.textures.data[entityid] = njin_res_tex_array[resource_tex_column]; 
                    world->archetype_ground->gfx_component.positions.data[entityid] = (vec4s){x, y, z}; 
                    world->archetype_ground->gfx_component.bounding_radii.data[entityid] = 4.f;
                } else {
                    printf("njin: levelparse: unknown type found\n");
                }
            memops_arena_temp_end(inner);
            }
        }
    memops_arena_temp_end(outer);
    }
}

void gops_archetype_landscape_allocate_from_file(memops_arena *arena, gops_world *world, const char *level_name) {
    string8 text = string8_read_file(arena, level_name);
    i32 archetype_landscape_alloc_max_capacity = gops_count_lines((char *)text.data, text.length);
    world->archetype_landscape = gops_archetype_landscape_allocate(arena, archetype_landscape_alloc_max_capacity);
}

void gops_archetype_landscape_initialize(memops_arena *arena, gops_world *world, const char *level_name) {
    world->archetype_landscape->entity_data.entity_length = 0;
    {
    memops_arena_temp outer = memops_arena_temp_begin(arena);

        string8 text = string8_read_file(arena, level_name);
        // printf("file contents = \n%s\n", text.data);
        Array_string8slice lines = string8slice_split_from_string8(arena, text, '\n');
        for (i32 i = 0; i < lines.length; i++) {
            // printf("[%d]:", i);
            // string8slice_print(lines.data[i]);
            Array_string8slice chunk = string8slice_split(arena, lines.data[i], ',');

            {
            memops_arena_temp inner = memops_arena_temp_begin(arena);

                char *name = string8slice_to_cstr_temp(arena, chunk.data[0]);
                f32 x = strtof(string8slice_to_cstr_temp(arena, chunk.data[1]), NULL);
                f32 y = strtof(string8slice_to_cstr_temp(arena, chunk.data[2]), NULL);
                f32 z = strtof(string8slice_to_cstr_temp(arena, chunk.data[3]), NULL);
                f32 rx = strtof(string8slice_to_cstr_temp(arena, chunk.data[4]), NULL);
                f32 ry = strtof(string8slice_to_cstr_temp(arena, chunk.data[5]), NULL);
                f32 rz = strtof(string8slice_to_cstr_temp(arena, chunk.data[6]), NULL);
                if (strcmp(name, "landscape") == 0) {
                    i32 entityid = gops_entity_data_add(&world->archetype_landscape->entity_data);
                    world->archetype_landscape->gfx_landscape_component.positions.data[entityid] = (vec4s){x, y, z};
                    world->archetype_landscape->gfx_landscape_component.rotations.data[entityid] = (vec4s){rx, ry, rz};
                    world->archetype_landscape->gfx_landscape_component.scales.data[entityid] = (vec4s){1.f, 1.f, 1.f};
                    world->archetype_landscape->gfx_landscape_component.bounding_radii.data[entityid] = 100.f;
                    world->archetype_landscape->gfx_landscape_component.shaders.data[entityid] = njin_res_shader_array[resource_shader_landscape];
                    world->archetype_landscape->gfx_landscape_component.textures_0.data[entityid] = njin_res_tex_array[resource_tex_checkerfloor];
                    world->archetype_landscape->gfx_landscape_component.textures_1.data[entityid] = njin_res_tex_array[resource_tex_stone];
                    world->archetype_landscape->gfx_landscape_component.textures_2.data[entityid] = njin_res_tex_array[resource_tex_stone];
                    world->archetype_landscape->gfx_landscape_component.textures_mask.data[entityid] = njin_res_tex_array[resource_tex_landscape_mask];
                    world->archetype_landscape->gfx_landscape_component.idxcounts.data[entityid] = njin_res_mesh_array[resource_mesh_landscape].indices_count;
                    world->archetype_landscape->gfx_landscape_component.vaos.data[entityid] = njin_res_mesh_array[resource_mesh_landscape].vao;
                } else {
                    printf("njin: levelparse: unknown type found\n");
                }
            memops_arena_temp_end(inner);
            }
        }
    memops_arena_temp_end(outer);
    }
}

void gops_archetype_dynamic_enemy_initialize(gops_world *world) {
    for (i32 entity_index = 1; entity_index < world->archetype_dynamic->entity_data.entity_border; ++entity_index) {
        world->archetype_dynamic->game_component.scales.data[entity_index] = (vec4s){.5f, .5f, .5f};
        world->archetype_dynamic->game_component.speeds.data[entity_index] = 1.f;
        world->archetype_dynamic->game_component.shapes.data[entity_index] = shape_circle;
        world->archetype_dynamic->dbgstate.vaos.data[entity_index] = njin_res_mesh_array[resource_mesh_circle].vao;
        world->archetype_dynamic->dbgstate.idxcounts.data[entity_index] = njin_res_mesh_array[resource_mesh_circle].indices_count;
        world->archetype_dynamic->dbgstate.shaders.data[entity_index] = njin_res_shader_array[resource_shader_unlit]; 
        world->archetype_dynamic->dbgstate.textures.data[entity_index] = njin_res_tex_array[resource_tex_white]; 
        world->archetype_dynamic->gfx_skin_component.modelskins.data[entity_index] = njin_res_modelskin_array[resource_meshskin_d]; 
        world->archetype_dynamic->gfx_skin_component.skinnedmeshid.data[entity_index] = resource_meshskin_d;
        world->archetype_dynamic->gfx_skin_component.shaders.data[entity_index] = njin_res_shader_array[resource_shader_skin]; 
        world->archetype_dynamic->gfx_skin_component.textures.data[entity_index] = njin_res_tex_array[resource_tex_taurus]; 
        world->archetype_dynamic->attribstate.health.data[entity_index] = 100.f; 
        world->archetype_dynamic->attribstate.maxhealth.data[entity_index] = 100.f; 
        world->archetype_dynamic->attribstate.damage.data[entity_index] = 10.f; 
        world->archetype_dynamic->attribstate.alive.data[entity_index] = true; 
        world->archetype_dynamic->actionstate.action_actuated.data[entity_index] = false; 
        world->archetype_dynamic->actionstate.action_stimulus.data[entity_index] = false;
        world->archetype_dynamic->actionstate.action_in_flight.data[entity_index] = false;
        world->archetype_dynamic->actionstate.action_time.data[entity_index] = 0.f; 
        world->archetype_dynamic->actionstate.action_reset.data[entity_index] = sops_animation_get_frames(&njin_res_anim_array[resource_anim_main]) * .5f; 
        world->archetype_dynamic->actionstate.animation_time.data[entity_index] = 0.f; 
        world->archetype_dynamic->actionstate.animation_reset.data[entity_index] = sops_animation_get_frames(&njin_res_anim_array[resource_anim_main]);
        world->archetype_dynamic->actionstate.can_move.data[entity_index] = false;
        world->archetype_dynamic->actionstate.anim_state_initialized.data[entity_index] = StateIdle;
        world->archetype_dynamic->actionstate.anim_states.data[entity_index] = StateIdle;
        // world.archetype_dynamic->actionstate.animators.data[entity_index] = animatorInitialize(&memory->permanent, &njin_res_anim_array[resource_anim_idle]);
        world->archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionMain] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_power], false, false, DamagePierce);
        world->archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionSpecial] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_shout], false, false, DamageNone);
        world->archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionDefense] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_shout], false, false, DamageNone);
        world->archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionDash] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_shout], false, false, DamageNone);
        world->archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionPower] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_shout], false, false, DamageNone);
        world->archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionTrait] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_shout], false, false, DamageNone);
        world->archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionUltimate] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_shout], false, false, DamageNone);
        world->archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionInteract] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_shout], false, false, DamageNone);
    }
}

void gops_archetype_dynamic_enemy_initialize_from_file(njin_memory *memory, gops_world *world, const char *level_file) {
    {
    memops_arena_temp outer = memops_arena_temp_begin(&memory->transient);

        string8 text = string8_read_file(&memory->transient, level_file);
        Array_string8slice lines = string8slice_split_from_string8(&memory->transient, text, '\n');

        for (i32 i = 0; i < lines.length; i++) {
            // Temp arena for cstr conversions
            {
            memops_arena_temp inner = memops_arena_temp_begin(&memory->transient);

                // Split "enemy,x,y,z,g"
                Array_string8slice chunk = string8slice_split(&memory->transient, lines.data[i], ',');

                char *name = string8slice_to_cstr_temp(&memory->transient, chunk.data[0]);
                char *xstr  = string8slice_to_cstr_temp(&memory->transient, chunk.data[1]);
                char *ystr  = string8slice_to_cstr_temp(&memory->transient, chunk.data[2]);
                char *zstr  = string8slice_to_cstr_temp(&memory->transient, chunk.data[3]);
                char *gstr  = string8slice_to_cstr_temp(&memory->transient, chunk.data[4]);

                f32 x = strtof(xstr, NULL);
                f32 y = strtof(ystr, NULL);
                f32 z = strtof(zstr, NULL);
                i32 g = atoi(gstr);

                // ---- ENTITY PARSE ----
                if (strcmp(name, "enemy") == 0) {
                    // NOTE: you were using i+1 before; is that deliberate?
                    world->archetype_dynamic->game_component.positions.data[i + 1] = (vec4s){x, y, z};
                }
                else if (strcmp(name, "wall") == 0) {
                    // nothing for now
                }
                else if (strcmp(name, "angel") == 0) {
                    // nothing for now
                }
                else {
                    printf("njin: levelenemyparse: unknown type found: %s\n", name);
                }
            memops_arena_temp_end(inner);
            }
        }
    memops_arena_temp_end(outer);
    }
}

void gops_archetype_dynamic_enemy_initialize_position_rectangular(gops_world *world) {
    f32 xpos[3] = {-2.f, 0.f, 4.f};
    f32 z = 2.f;
    for (i32 i = 1; i < world->archetype_dynamic->entity_data.entity_border; ++i) {
        // i32 EntityIndex = gops_entity_data_add(&world->archetype_dynamic->entity_data);
        world->archetype_dynamic->game_component.positions.data[i] = (vec4s){xpos[i % 3], 0.f, z};
        if (i % 3 == 0) {
            z += 2.f;
        }
    }
}

void gops_archetype_dynamic_allocate_from_file(memops_arena *arena, gops_world *world, const char *level_enemy_name) {
    i32 archetype_dynamic_alloc_max_capacity = 0;

    {
    memops_arena_temp outer = memops_arena_temp_begin(arena);

        string8 text = string8_read_file(arena, level_enemy_name);
        Array_string8slice lines = string8slice_split_from_string8(arena, text, '\n');

        for (i32 i = 0; i < lines.length; i++) {
            Array_string8slice chunk = string8slice_split(arena, lines.data[i], ',');

            {
            memops_arena_temp inner = memops_arena_temp_begin(arena);

                char *name = string8slice_to_cstr_temp(arena, chunk.data[0]);

                if (strcmp(name, "enemy") == 0 || strcmp(name, "enemytype0") == 0 || strcmp(name, "enemytype1") == 0) {
                    archetype_dynamic_alloc_max_capacity += 1;
                } else {
                    printf("njin: levelparse: unknown type found: %s\n", name);
                }

            memops_arena_temp_end(inner);
            }
        }

    memops_arena_temp_end(outer);
    }

    world->archetype_dynamic = gops_archetype_dynamic_allocate(arena, archetype_dynamic_alloc_max_capacity);

    for (i32 i = 0; i < world->archetype_dynamic->entity_data.entity_border; ++i) {
        world->archetype_dynamic->actionstate.animators.data[i] =
            sops_animator_initialize(arena, &njin_res_anim_array[resource_anim_goat_idle]);
    }

    world->archetype_guibars = gops_archetype_gui_bars_allocate(arena, archetype_dynamic_alloc_max_capacity);
    world->archetype_guibuttons = gops_archetype_gui_buttons_allocate(arena, ButtonCount);
    world->archetype_sprite = gops_archetype_sprite_allocate(arena, 1);
    world->archetype_slash = gops_archetype_slash_allocate(arena, archetype_dynamic_alloc_max_capacity);
}

void gops_archetype_dynamic_initialize(njin_memory *memory, gops_world *world, const char *level_enemy_name) {
    // backgroundcolor = (vec4s) {.x = 0.f, .y = 0.f, .z = 0.f};

    world->archetype_guibuttons->entity_data.entity_length = 0;
    world->archetype_guibuttons->gui_buttons_state.textures.data[0] = njin_res_tex_array[resource_gui_button_trait];
    world->archetype_guibuttons->gui_buttons_state.textures.data[1] = njin_res_tex_array[resource_gui_button_attack];
    world->archetype_guibuttons->gui_buttons_state.textures.data[2] = njin_res_tex_array[resource_gui_button_power];
    world->archetype_guibuttons->gui_buttons_state.textures.data[3] = njin_res_tex_array[resource_gui_button_special];
    world->archetype_guibuttons->gui_buttons_state.textures.data[4] = njin_res_tex_array[resource_gui_button_defense];
    world->archetype_guibuttons->gui_buttons_state.textures.data[5] = njin_res_tex_array[resource_gui_button_ultimate];
    world->archetype_guibuttons->gui_buttons_state.textures.data[6] = njin_res_tex_array[resource_gui_button_dash];
    world->archetype_guibuttons->gui_buttons_state.textures.data[7] = njin_res_tex_array[resource_gui_button_interact];
    for (i32 i = 0; i < ButtonCount; ++i) {
        gops_entity_data_add(&world->archetype_guibuttons->entity_data);
    }

    world->archetype_sprite->entity_data.entity_length = 0;
    gops_entity_data_add(&world->archetype_sprite->entity_data);
    world->archetype_sprite->vaos.data[0] = njin_res_mesh_array[resource_mesh_sprite].vao;
    world->archetype_sprite->idxcounts.data[0] = njin_res_mesh_array[resource_mesh_sprite].indices_count;
    world->archetype_sprite->shaders.data[0] = njin_res_shader_array[resource_shader_fx_sprite];
    world->archetype_sprite->textures.data[0] = njin_res_tex_array[resource_tex_fx_sprite_shockwave];
    world->archetype_sprite->models.data[0] = glms_mat4_identity();

    world->archetype_slash->entity_data.entity_length = 0;
    for (i32 i = 0; i < world->archetype_dynamic->entity_data.entity_border; i++) {
        gops_entity_data_add(&world->archetype_slash->entity_data);
        if (i == 0) {
            gops_archetype_slash_setup(world->archetype_slash, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
        } else {
            gops_archetype_slash_setup(world->archetype_slash, i, resource_mesh_slashu, resource_shader_fx_slash, resource_tex_slash, slash_timing);
        }
    }

    // dynamic archetype entity id generate
    world->archetype_dynamic->entity_data.entity_length = 0;
    // Hero is Zero
    EntityHero = gops_entity_data_add(&world->archetype_dynamic->entity_data);

    // start from 1 coz player already acquired id above ^
    for (i32 i = 1; i < world->archetype_dynamic->entity_data.entity_border; ++i) { 
        i32 EntityIndex = gops_entity_data_add(&world->archetype_dynamic->entity_data);
    }

    // button cooldowns
    gpubuffer_buttons_max_state[ButtonTrait] = 10.f;
    gpubuffer_buttons_max_state[ButtonAttack] = .1f;
    gpubuffer_buttons_max_state[ButtonPower] = 10.f;
    gpubuffer_buttons_max_state[ButtonSpecial] = 10.f;
    gpubuffer_buttons_max_state[ButtonDefense] = 10.f;
    gpubuffer_buttons_max_state[ButtonUltimate] = 10.f;
    gpubuffer_buttons_max_state[ButtonDash] = 3.f;
    gpubuffer_buttons_max_state[ButtonInteract] = 3.f;

    gops_archetype_dynamic *archetype_dynamic = world->archetype_dynamic;
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_border; i++) {
        archetype_dynamic->actionstate.can_move.data[i] = true;
        archetype_dynamic->actionstate.can_rotate.data[i] = true;
    }

    gops_archetype_dynamic_hero_initialize(world);
    gops_archetype_dynamic_enemy_initialize(world);

    // gops_archetype_dynamic_enemy_initialize_position_rectangular();
    gops_archetype_dynamic_enemy_initialize_from_file(memory, world, level_enemy_name);
    // cache initial positions
    for (i32 i = 0; i < world->archetype_dynamic->entity_data.entity_length; ++i) {
        archetype_dynamic_initial_positions[i] = world->archetype_dynamic->game_component.positions.data[i];
    }


    // light_sun_dir = (vec4s) {0.3f, -1.0f, -0.3f};
    // light_sun_dif = (vec4s) {1.0f, 0.9f, 0.6}; light_sun_dif = glms_vec3_scale(light_sun_dif, 0.7f);
    light_sun_dir = (vec4s) {.4f, -1.0f, -.6f};
    light_sun_dif = (vec4s) {0.65f, 0.85f, 1.0f}; light_sun_dif = glms_vec4_scale(light_sun_dif, 1.0f);
    light_sun_amb = (vec4s) {0.34f, 0.27f, 0.40f}; light_sun_amb = glms_vec4_scale(light_sun_amb, 1.0f);
    light_sun_spc = (vec4s) {1.0f, 1.0f, 1.0f}; light_sun_spc = glms_vec4_scale(light_sun_spc, 0.0f);

    // note(ibrahim): fix later!
    // gops_archetype_light *archetype_light = world->archetype_light;
    // archetype_light->entity_data.entity_length = 0;
    // light_pt_pos0 = (vec4s) {4.f, 3.f, 4.f};
    // EntityLights[0] = gops_gfx_component_initialize(&archetype_light->entity_data, &archetype_light->gfx_component, light_pt_pos0, (vec4s) {0.f, 0.f, 0.f}, (vec4s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    // light_pt_pos1 = (vec4s) {-4.f, 3.f, 4.f};
    // EntityLights[1] = gops_gfx_component_initialize(&archetype_light->entity_data, &archetype_light->gfx_component, light_pt_pos1, (vec4s) {0.f, 0.f, 0.f}, (vec4s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    // light_pt_pos2 = (vec4s) {1.f, 3.f, -1.f};
    // EntityLights[2] = gops_gfx_component_initialize(&archetype_light->entity_data, &archetype_light->gfx_component, light_pt_pos2, (vec4s) {0.f, 0.f, 0.f}, (vec4s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    // light_pt_pos3 = (vec4s) {-1.f, 3.f, -1.f};
    // EntityLights[3] = gops_gfx_component_initialize(&archetype_light->entity_data, &archetype_light->gfx_component, light_pt_pos3, (vec4s) {0.f, 0.f, 0.f}, (vec4s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);


    for (i32 i = 0; i < world->archetype_dynamic->entity_data.entity_length; ++i) {
        world->archetype_dynamic->gfx_skin_component.models.data[i] = glms_mat4_identity();
    }
    for (i32 i = 0; i < world->archetype_static->entity_data.entity_length; ++i) {
        world->archetype_static->gfx_component.models.data[i] = glms_mat4_identity();
    }
    for (i32 i = 0; i < world->archetype_guibars->entity_data.entity_length; ++i) {
        world->archetype_guibars->guibarsstate.models.data[i] = glms_mat4_identity();
    }
    for (i32 i = 0; i < ButtonCount; ++i) {
        world->archetype_guibuttons->gui_buttons_state.models.data[i] = glms_mat4_identity();
    }

    world->archetype_guibars->entity_data.entity_length = world->archetype_dynamic->entity_data.entity_border;

    // gridUpdateEntities(world.archetype_dynamic, gridcellsize);
    // MapIterator_Array_i32 griditerator = MapIterator_Array_i32_create(grid);
    // while (MapIterator_Array_i32_next(&griditerator)) {
    //     const char *name = griditerator.key;
    //     i32 *data = griditerator.val.data;
    //     u64 border = griditerator.val.border;
    //     u64 id = griditerator.val.length;
    //     printf("arr = %p, %llu, %llu\n", data, border, id);
    // }

    // printf("njin: world.archetype_dynamic.entity_length = %d\n", world.archetype_dynamic->entity_data.entity_length);
    // printf("njin: world.archetype_static.entity_length = %d\n", world.archetype_static->entity_data.entity_length);
    // printf("njin: states initialization: complete\n");
    // puts("");
}

void gops_archetype_dynamic_hero_initialize(gops_world *world) {
    // EntityHero = gops_entity_data_add(&world.archetype_dynamic->entity_data);
    world->archetype_dynamic->game_component.positions.data[EntityHero] = (vec4s){0.f, 0.f, 0.f};
    world->archetype_dynamic->game_component.scales.data[EntityHero] = (vec4s){.5f, .5f, .5f};
    // world.archetype_dynamic->game_component.scales.data[EntityHero] = (vec4s){1.f, 1.f, 1.f};
    world->archetype_dynamic->game_component.speeds.data[EntityHero] = 8.f;
    world->archetype_dynamic->game_component.shapes.data[EntityHero] = shape_circle;
    world->archetype_dynamic->dbgstate.vaos.data[EntityHero] = njin_res_mesh_array[resource_mesh_circle].vao;
    world->archetype_dynamic->dbgstate.idxcounts.data[EntityHero] = njin_res_mesh_array[resource_mesh_circle].indices_count;
    world->archetype_dynamic->dbgstate.shaders.data[EntityHero] = njin_res_shader_array[resource_shader_unlit];
    world->archetype_dynamic->dbgstate.textures.data[EntityHero] = njin_res_tex_array[resource_tex_white];

    world->archetype_dynamic->gfx_skin_component.modelskins.data[EntityHero] = njin_res_modelskin_array[resource_meshskin_goat];
    world->archetype_dynamic->gfx_skin_component.skinnedmeshid.data[EntityHero] = resource_meshskin_goat;
    world->archetype_dynamic->gfx_skin_component.shaders.data[EntityHero] = njin_res_shader_array[resource_shader_skin];
    world->archetype_dynamic->gfx_skin_component.textures.data[EntityHero] = njin_res_tex_array[resource_tex_guts];

    world->archetype_dynamic->attribstate.health.data[EntityHero] = 100.f;
    world->archetype_dynamic->attribstate.maxhealth.data[EntityHero] = 100.f;
    world->archetype_dynamic->attribstate.damage.data[EntityHero] = 60.f;
    world->archetype_dynamic->attribstate.alive.data[EntityHero] = true;

    world->archetype_dynamic->actionstate.action_main_cooldown.data[EntityHero] = 0.f;
    world->archetype_dynamic->actionstate.action_special_cooldown.data[EntityHero] = 0.f;
    world->archetype_dynamic->actionstate.action_defense_cooldown.data[EntityHero] = 0.f;
    world->archetype_dynamic->actionstate.action_dash_cooldown.data[EntityHero] = 0.f;
    world->archetype_dynamic->actionstate.action_power_cooldown.data[EntityHero] = 0.f;
    world->archetype_dynamic->actionstate.action_trait_cooldown.data[EntityHero] = 0.f;
    world->archetype_dynamic->actionstate.action_ultimate_cooldown.data[EntityHero] = 0.f;
    world->archetype_dynamic->actionstate.action_interact_cooldown.data[EntityHero] = 0.f;

    world->archetype_dynamic->actionstate.action_actuated.data[EntityHero] = false;
    world->archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = false;
    world->archetype_dynamic->actionstate.action_in_flight.data[EntityHero] = false;
    world->archetype_dynamic->actionstate.action_time.data[EntityHero] = 0.f;
    world->archetype_dynamic->actionstate.action_reset.data[EntityHero] = sops_animation_get_frames(&njin_res_anim_array[resource_anim_goat_main]) * .5f;
    world->archetype_dynamic->actionstate.animation_time.data[EntityHero] = 0.f;
    world->archetype_dynamic->actionstate.animation_reset.data[EntityHero] = sops_animation_get_frames(&njin_res_anim_array[resource_anim_goat_main]);
    world->archetype_dynamic->actionstate.can_move.data[EntityHero] = false;
    world->archetype_dynamic->actionstate.anim_state_initialized.data[EntityHero] = StateIdle;
    world->archetype_dynamic->actionstate.anim_states.data[EntityHero] = StateIdle;
    // world.archetype_dynamic->actionstate.animators.data[EntityHero] = animatorInitialize(&memory->permanent, &njin_res_anim_array[resource_anim_goat_idle]);
    world->archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionMain] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_goat_main], false, false, DamageCleave);
    world->archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionSpecial] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_goat_magic], false, false, DamageCleave);
    world->archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionDefense] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_goat_shout], false, false, DamageCleave);
    world->archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionDash] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_goat_dash], false, false, DamageNone);
    world->archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionPower] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_goat_power], false, false, DamageCleave);
    world->archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionTrait] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_goat_trait], false, false, DamageRadial);
    world->archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionUltimate] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_goat_ultimate], false, false, DamageRadial);
    world->archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionInteract] = gops_action_component_fragment_initialize(njin_res_anim_array[resource_anim_goat_interact], false, false, DamageNone);
}
