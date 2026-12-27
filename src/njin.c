#include "njin.h"

#include "Array_i32.h"
#include "gops.h"
#include "saha.h"
#include "sops.h"
#include "shops.h"
#include "guiops.h"

#include "string8_containers.h"
#include "string8slice.h"
#include "string8slice_containers.h"
#include <stdio.h>

//---------------------------------------------------------------------------------------------------
// entity
//---------------------------------------------------------------------------------------------------
gops_action last_stimulus = ActionNone;
f32 down_time = 0.f;

//---------------------------------------------------------------------------------------------------
// $imgui
//---------------------------------------------------------------------------------------------------
guiops_ui_gpu ui_gpu;
guiops_input ui_input;

//---------------------------------------------------------------------------------------------------
// $globals
//---------------------------------------------------------------------------------------------------
typedef struct gops_gameplay_data gops_gameplay_data;
struct gops_gameplay_data {
    i32 level_id;
    i32 enemies_dead;
    i32 enemies_total;
    b32 request_next_level;
    b32 is_paused;
};
gops_gameplay_data gameplay_data = {};

void gops_world_load_on_request(njin_memory *memory, gops_world *world, gops_gameplay_data *gameplay_data) {
    if (gameplay_data->request_next_level == true) {
        gameplay_data->level_id += 1;
        gameplay_data->request_next_level = false;
        // unload landscape & landscape mask
        sops_mesh_deinitialize(&njin_res_mesh_array[resource_mesh_landscape]);
        shops_texture_deinitialize(&njin_res_tex_array[resource_tex_landscape_mask]);
        njinTexture texture = {};
        // load new landscape & landscape mask
        {
        memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
            char world_id_string_buffer[256];
            i32 world_id_string_buffer_len = itos(gameplay_data->level_id, world_id_string_buffer);
            string8 landscape_texture_resource_path = string8_from_cstr(&memory->transient, "resources/landscape/mesh/landscape.");
            string8_append_cstr(&memory->transient, &landscape_texture_resource_path, world_id_string_buffer);
            string8_append_cstr(&memory->transient, &landscape_texture_resource_path, ".fbx");
            njin_res_mesh_array[resource_mesh_landscape] = sops_mesh_initialize((char *)landscape_texture_resource_path.data);
        memops_arena_temp_end(arena_temp);
        }
        {
        memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
            char world_id_string_buffer[256];
            i32 world_id_string_buffer_len = itos(gameplay_data->level_id, world_id_string_buffer);
            string8 landscape_mask_resource_path = string8_from_cstr(&memory->transient, "resources/landscape/texture/mask.");
            string8_append_cstr(&memory->transient, &landscape_mask_resource_path, world_id_string_buffer);
            string8_append_cstr(&memory->transient, &landscape_mask_resource_path, ".png");
            shops_texture_load_png_mask(&texture, (char *)landscape_mask_resource_path.data, &njin_res_tex_array[resource_tex_landscape_mask]);
        memops_arena_temp_end(arena_temp);
        }
        // nuke arena
        gops_world_unload(memory, world);
        gops_world_load(memory, world, gameplay_data->level_id);
    }
}

vec4s cam_pos;
static_global gops_world world;

// MVP perspective matrices
mat4s view;
mat4s proj;
vec4s frustum_planes[6];

// MVP orthographic matrices
mat4s guiview;
mat4s guiproj;
mat4s guimodel;

// models
// Model *importedmodel;
// Model *importedmodel2;

Array_string8 bone_uniforms;
char boneindexstringbuffer[8];
// ^interestingly, sprintf doesn't care about const-ness^

// grid seperation
Map_Array_i32 *grid;
char gridkeybuffer[3];

// triangle collision
mat4s tmodel;
mat4s tptsmodl[3];
u32 tidx[3] = {0, 1 ,2};
phops_tri3 visibilitytriangle3;
phops_tri4 visibilitytriangle4;

//---------------------------------------------------------------------------------------------------
// gameplay
//---------------------------------------------------------------------------------------------------

// void gameStateSetAngleToVelocity(gops_game_component *game_component, i32 entity) {
//     vec4s vel = (vec4s){ game_component->velocities.data[entity].x, 0.f, game_component->velocities.data[entity].z};
//     vel = glms_vec3_normalize(vel);
//     vec4s b = (vec4s){ 0.f, 0.f, 1.f }; // reference vector to extract angle
//     if (glms_vec3_norm(vel)) {
//         game_component->rotations.data[entity].y = glms_vec3_angle(vel, b);
//         if (vel.x < 0.f) {
//             b = glms_vec3_scale(b, -1.f);
//             game_component->rotations.data[entity].y = glms_vec3_angle(vel, b);
//             game_component->rotations.data[entity].y += Pi;
//         }
//     }
// }

void gameStateSetAngleToVelocity(gops_game_component *game_component, i32 entity) {
    vec4s vel = (vec4s){ game_component->velocities.data[entity].x, 0.f, game_component->velocities.data[entity].z};
    if (glms_vec4_norm(vel)) {
        game_component->rotations.data[entity].y = atan2f(vel.x, vel.z);
    }
}

typedef union GridEncoding GridEncoding;
union GridEncoding {
    char cells[3];
    struct {
        char x;
        char y;
        char z;
    };
};

#define gridcellsize 10.f
void gridUpdateEntities(memops_arena *arena, gops_archetype_dynamic *archetype_dynamic, f32 cellsize) {
    grid = Map_Array_i32_create(arena);
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; i++) {
        vec4s position = archetype_dynamic->game_component.positions.data[i];
        // printf("cell[%d] = {%f, %f}\n", i, position.x, position.z);
        ivec4s cell = { floor(position.x / cellsize), 0.f, floor(position.z / cellsize) };
        gridkeybuffer[0] = (char)floor(position.x/cellsize);
        gridkeybuffer[1] = (char)floor(position.z/cellsize);
        gridkeybuffer[2] = 0;
        /*log("%d", (char)gridkeybuffer[0]);*/
        /*log("%d", (char)gridkeybuffer[1]);*/
        /*log("%d", (char)gridkeybuffer[2]);*/
        Array_i32 *cellcontainer = Map_Array_i32_get(arena, grid, gridkeybuffer);
        if (!cellcontainer) {
            Map_Array_i32_set(arena, grid, gridkeybuffer, (Array_i32) {0});
            // this should be guranteed to exist
            cellcontainer = Map_Array_i32_get(arena, grid, gridkeybuffer);
            // printf("cellcontainer = %p\n", cellcontainer);
        }
        // if the thing is the last element you can expand it
        Array_i32_append(arena, cellcontainer, i);
        gridkeybuffer[0] = 0;
        gridkeybuffer[1] = 0;
        gridkeybuffer[2] = 0;
    }
}

void gridPopulateKeys(memops_arena *arena) {
    grid = Map_Array_i32_create(arena);
    i32 const numberofcells = 32;
    i32 const halfcount = numberofcells / 2;
    i32 const cellscale = 10;
    for (i32 i = -halfcount; i < halfcount; i++) {
        for (i32 j = -halfcount; j < halfcount; j++) {
            ivec4s cell = { i * cellscale, 0, j * cellscale};
            // sprintf(gridkeybuffer, "{%d, %d, %d}", cell.x, cell.y, cell.z);
            Array_i32 *cellcontainer = Map_Array_i32_get(arena, grid, gridkeybuffer);
            if (!cellcontainer) {
                Map_Array_i32_set(arena, grid, gridkeybuffer, (Array_i32) {0});
                cellcontainer = Map_Array_i32_get(arena, grid, gridkeybuffer);
                *cellcontainer = Array_i32_reserve(arena, 64);
            }
        }
    }
}

void gridUpdateEntitiesDestroy(memops_arena *arena) {
    // seems like the iterator doesnt mutate the original data
    // which forces us to nuke the hashmap. custom allocator would be great!
    MapIterator_Array_i32 iter = MapIterator_Array_i32_create(arena, grid);
    while (MapIterator_Array_i32_next(arena, &iter)) {
        Array_i32_destroy(arena, &iter.val);
    }
    Map_Array_i32_destroy(arena, grid);
}


void damageApply(gops_attribute_component *attribstate, i32 instigatorid, i32 receiverid) {
    attribstate->health.data[receiverid] -= attribstate->damage.data[instigatorid];
    attribstate->health.data[receiverid] = glm_clamp(attribstate->health.data[receiverid], 0.f, attribstate->maxhealth.data[receiverid]);
}

void damageApplyPierce(memops_arena *arena, gops_archetype_dynamic *archetype_dynamic) {
    // printf("execute: damageApplyPierce\n");
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        for (i32 j = 0; j < archetype_dynamic->entity_data.entity_length; ++j) {
            if (i != j) {
                // log("{%d, %d}, isfacing: %d", i, j, phops_is_facing(&archetype_dynamic->game_component, i, j, 3.f));
                //  && archetype_dynamic->actionstate.animation_time.data[i] < archetype_dynamic->actionstate.action_reset.data[i] + 0.1f
                // if (archetype_dynamic->actionstate.action_actuated.data[i] == false) { }
                // printf("isfacing: %d\n", phops_is_facing(&archetype_dynamic->game_component, i, j, 3.f));
                // printf("action_time >= action_reset: %d\n", archetype_dynamic->actionstate.action_time.data[i] >= archetype_dynamic->actionstate.action_reset.data[i]);
                // printf("action_actuated: %d\n", archetype_dynamic->actionstate.action_actuated.data[i] == false);
                if (phops_is_facing(&archetype_dynamic->game_component, i, j, 3.f) && 
                    archetype_dynamic->actionstate.action_time.data[i] >= archetype_dynamic->actionstate.action_reset.data[i] && 
                    archetype_dynamic->actionstate.action_actuated.data[i] == false) {
                        archetype_dynamic->actionstate.action_actuated.data[i] = true;
                        // do damage
                        damageApply(&archetype_dynamic->attribstate, i, j);
                        // archetype_dynamic->attribstate.health.data[j] -= archetype_dynamic->attribstate.damage.data[i];
                        // archetype_dynamic->attribstate.health.data[j] = glm_clamp(archetype_dynamic->attribstate.health.data[j], 0.f, archetype_dynamic->attribstate.maxhealth.data[j]);
                }
            }
        }
    }
}

void damageApplyCleaved(memops_arena *arena, gops_archetype_dynamic *archetype_dynamic, i32 entityid) {
        memops_arena_temp arena_temp = memops_arena_temp_begin(arena);
        // printf("execute: damageApplyCleaved\n");
        // log("entityheropos = {%f, %f, %f}", archetype_dynamic->game_component.positions.data[entityid].x, archetype_dynamic->game_component.positions.data[entityid].y, archetype_dynamic->game_component.positions.data[entityid].z); 
        // log("tpos0 = {%f, %f, %f}", visibilitytriangle4.p0.x, visibilitytriangle4.p0.y, visibilitytriangle4.p0.z);
        // log("tpos1 = {%f, %f, %f}", visibilitytriangle4.p1.x, visibilitytriangle4.p1.y, visibilitytriangle4.p1.z);
        // log("tpos2 = {%f, %f, %f}", visibilitytriangle4.p2.x, visibilitytriangle4.p2.y, visibilitytriangle4.p2.z);
        // NOTE: memops_arena sub_arena = arenaFrame(&current_arena)
        // void *memory_location = memops_arena_get_pos(arena);
        vec4s position = archetype_dynamic->game_component.positions.data[entityid];
        visibilitytriangle4 = phops_triangle4_build_from_triangle3(visibilitytriangle3); // object space
        tmodel = glms_mat4_identity();
        tmodel = glms_translate(tmodel, (vec3s){position.x, position.y, position.z});
        tmodel = glms_rotate_x(tmodel, archetype_dynamic->game_component.rotations.data[entityid].x);
        tmodel = glms_rotate_y(tmodel, archetype_dynamic->game_component.rotations.data[entityid].y);
        tmodel = glms_rotate_z(tmodel, archetype_dynamic->game_component.rotations.data[entityid].z);
        tmodel = glms_scale(tmodel, (vec3s){1.f, 1.f, 1.f});
        visibilitytriangle4.p0 = glms_mat4_mulv(tmodel, visibilitytriangle4.p0);
        visibilitytriangle4.p1 = glms_mat4_mulv(tmodel, visibilitytriangle4.p1);
        visibilitytriangle4.p2 = glms_mat4_mulv(tmodel, visibilitytriangle4.p2);
        Array_i32 entitiestodamage = {0};
        for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
            if (i != entityid) {
                if (phops_is_inside_triangle(&archetype_dynamic->game_component, entityid, i, visibilitytriangle4)) {
                    Array_i32_append(arena, &entitiestodamage, i);
                }
            }
        }
        // log("entitiestodamage.length = %llu", entitiestodamage.length);
        if ((archetype_dynamic->actionstate.action_time.data[entityid] >= archetype_dynamic->actionstate.action_reset.data[entityid]) && 
            archetype_dynamic->actionstate.action_actuated.data[entityid] == false) {
            archetype_dynamic->actionstate.action_actuated.data[entityid] = true;
            if (entitiestodamage.length > 0) {
                for (i32 i = 0; i < entitiestodamage.length; ++i) {
                    damageApply(&archetype_dynamic->attribstate, entityid, entitiestodamage.data[i]);
                }
            }
        }
        Array_i32_destroy(arena, &entitiestodamage);
        memops_arena_temp_end(arena_temp);
}

void damageApplyRadial(memops_arena *arena, gops_archetype_dynamic *archetype_dynamic, i32 entityid) {
    // void *memory_location = memops_arena_get_pos(arena);
    memops_arena_temp arena_temp = memops_arena_temp_begin(arena);
    // printf("execute: damageApplyRadial\n");
    Array_i32 entitiestodamage = {0};
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        if (i != entityid) {
            if (phops_is_inside_radius(&archetype_dynamic->game_component, entityid, i, 3.f)) {
                Array_i32_append(arena, &entitiestodamage, i);
            }
        }
    }
    // log("entitiestodamage.length = %llu", entitiestodamage.length);
    if (entitiestodamage.length > 0) {
        if (archetype_dynamic->actionstate.action_time.data[entityid] >= archetype_dynamic->actionstate.action_reset.data[entityid] && 
            archetype_dynamic->actionstate.action_actuated.data[entityid] == false) {
            archetype_dynamic->actionstate.action_actuated.data[entityid] = true;
            for (i32 i = 0; i < entitiestodamage.length; ++i) {
                i32 entityidtodamage = entitiestodamage.data[i];
                damageApply(&archetype_dynamic->attribstate, entityid, entityidtodamage);
            }
        }
    }
    Array_i32_destroy(arena, &entitiestodamage);
    memops_arena_temp_end(arena_temp);
}

// action could come from stimulus or from `action` variable
// action here gets reset to zero
void damageProcessType(memops_arena *arena, gops_archetype_dynamic *archetype_dynamic, i32 entityid, gops_action action) {
    switch (archetype_dynamic->actionstate.action_component_payloads.data[entityid].action_state_fragments.data[action].damage_type) {
        case DamagePierce: {
            damageApplyPierce(arena, archetype_dynamic);
        } break;
        case DamageCleave: {
            damageApplyCleaved(arena, archetype_dynamic, entityid);
        } break;
        case DamageRadial: {
            damageApplyRadial(arena, archetype_dynamic, entityid);
        } break;
        case DamageCount: {
            __debugbreak();
        } break;
        default:
            // printf("default: %d\n", archetype_dynamic->actionstate.action_component_payloads.data[entityid].action_state_fragments.data[action].damage_type);
        break;
    }
}

DWORD WINAPI threadProc(LPVOID lpParameter) {
    char *string_to_print = lpParameter;
    for (;;) {
        // OutputDebugString(string_to_print);
        Sleep(1000);
    }
    return 0;
}

void njin_resource_load(njin_memory *memory) {
    // MVP
    view = glms_mat4_identity();
    proj = glms_mat4_identity();

    guiview = glms_mat4_identity();
    guiproj = glms_mat4_identity();
    guimodel = glms_mat4_identity();

    // $skeletal_meshes
    // note(ibrahim): the fragility of the animation system is starting to rear its ugly head...
    // since we are using assimp, the logic doesn't really pick up all the bones in `sops_mesh_skin_setup_render()`
    // but the animation system does `sops_animation_initialize()` picks up all the bones...
    // we'll just use that for now, which creates a dependency on actually having an animation per skinned mesh
    // we should completely re-implement the animation system in a custom format or debug the current one
    // setup GPU data
    // extract animation information with complete boneinfomap
    printTimingStart();
    // sops_model_skin_load(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/anim/charac.fbx");
    bone_uniforms = Array_string8_reserve(&memory->permanent, 100);
    void *memory_location = memops_arena_get_pos(&memory->permanent);
    for (i32 i = 0; i < 100; i++) {
        string8 s = string8_reserve(&memory->permanent, 32);
        string8_append_cstr(&memory->permanent, &s, "finalBonesMatrices[");
        char buf[16];
        snprintf(buf, sizeof(buf), "%d", i);
        string8_append_cstr(&memory->permanent, &s, buf);
        string8_append_cstr(&memory->permanent, &s, "]");
        Array_string8_append(&memory->permanent, &bone_uniforms, s);
    }
    sops_model_skin_load(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/Goat/mesh/Goat.fbx");
    sops_mesh_skin_setup_render(&njin_res_modelskin_array[resource_meshskin_goat].meshes.data[0]);
    njin_res_anim_array[resource_anim_goat_idle] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/Goat/anim/idle.fbx");
    njin_res_anim_array[resource_anim_goat_run] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/Goat/anim/run.fbx");
    njin_res_anim_array[resource_anim_goat_main] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/Goat/anim/swipe.fbx");
    njin_res_anim_array[resource_anim_goat_shout] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/Goat/anim/bash.fbx");
    njin_res_anim_array[resource_anim_goat_magic] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/Goat/anim/impale.fbx");
    njin_res_anim_array[resource_anim_goat_trait] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/Goat/anim/trait.fbx");
    njin_res_anim_array[resource_anim_goat_power] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/Goat/anim/power.fbx");
    njin_res_anim_array[resource_anim_goat_dash] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/Goat/anim/dash.fbx");
    njin_res_anim_array[resource_anim_goat_interact] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/Goat/anim/interact.fbx");
    njin_res_anim_array[resource_anim_goat_ultimate] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_goat], "resources/Goat/anim/ulti.fbx");
    printTimingEnd("goat.fbx");
    printTimingStart();
    sops_model_skin_load(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/mesh/taurus.fbx");
    sops_mesh_skin_setup_render(&njin_res_modelskin_array[resource_meshskin_d].meshes.data[0]);
    njin_res_anim_array[resource_anim_idle] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/idle.fbx");
    njin_res_anim_array[resource_anim_run] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/run.fbx");
    njin_res_anim_array[resource_anim_main] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/swipe.fbx");
    njin_res_anim_array[resource_anim_shout] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/bash.fbx");
    njin_res_anim_array[resource_anim_magic] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/impale.fbx");
    njin_res_anim_array[resource_anim_trait] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/trait.fbx");
    njin_res_anim_array[resource_anim_power] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/power.fbx");
    njin_res_anim_array[resource_anim_dash] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/dash.fbx");
    njin_res_anim_array[resource_anim_interact] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/interact.fbx");
    njin_res_anim_array[resource_anim_ultimate] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/ulti.fbx");
    njin_res_anim_array[resource_anim_swipeslow] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/swipeslow.fbx");
    njin_res_anim_array[resource_anim_powerslow] = sops_animation_initialize(&memory->permanent, &njin_res_modelskin_array[resource_meshskin_d], "resources/taurus/anim/powerslow.fbx");
    printTimingEnd("enemy.fbx");

    // $static_meshes
    printTimingStart();
    // i32 m[] = {resource_mesh_circle, resource_mesh_box, resource_mesh_wall, resource_mesh_pig, resource_mesh_crag};
    // njin_res_mesh_array[resource_mesh_pig] = sops_mesh_initialize(pig);
    // njin_res_mesh_array[resource_mesh_crag] = sops_mesh_initialize(crag);
    njin_res_mesh_array[resource_mesh_wall] = sops_mesh_initialize("resources/wall/mesh/wall.fbx");
    njin_res_mesh_array[resource_mesh_column] = sops_mesh_initialize("resources/column/mesh/column.fbx");
    njin_res_mesh_array[resource_mesh_circle] = sops_mesh_initialize("resources/meshes/circle.fbx");
    njin_res_mesh_array[resource_mesh_box] = sops_mesh_initialize("resources/meshes/box.fbx");
    njin_res_mesh_array[resource_mesh_square] = sops_mesh_initialize("resources/meshes/square.fbx");
    njin_res_mesh_array[resource_mesh_ground] = sops_mesh_initialize("resources/meshes/ground.fbx");
    njin_res_mesh_array[resource_mesh_angel] = sops_mesh_initialize("resources/angel/mesh/angel.fbx");
    njin_res_mesh_array[resource_mesh_sprite] = sops_mesh_initialize("resources/meshes/sprite.fbx");
    njin_res_mesh_array[resource_mesh_slash] = sops_mesh_initialize("resources/meshes/slash.fbx");
    njin_res_mesh_array[resource_mesh_slashf] = sops_mesh_initialize("resources/meshes/slashf.fbx");
    njin_res_mesh_array[resource_mesh_slashp] = sops_mesh_initialize("resources/meshes/slashp.fbx");
    njin_res_mesh_array[resource_mesh_slasht] = sops_mesh_initialize("resources/meshes/slasht.fbx");
    njin_res_mesh_array[resource_mesh_slashu] = sops_mesh_initialize("resources/meshes/slashu.fbx");
    njin_res_mesh_array[resource_mesh_landscape] = sops_mesh_initialize("resources/landscape/mesh/landscape.0.fbx");
    // vec4s verts[] = {{1.f, 0.f, 1.f}, {-1.f, 0.f, 1.f}, {0.f, 0.f, 0.f}};;
    visibilitytriangle3 = phops_triangle3_build(3.f, 3.f, .1f);
    njin_res_mesh_array[resource_mesh_triangle] = (sops_mesh) {
        .indices_count = 3,
        .vertices_count = 3 * 3, // 3 points * 3 floats * sizeof(f32)
        .vertices = (f32 *)&visibilitytriangle3,
        .indices = tidx,
    };
    sops_mesh_vao_gen_pos(&njin_res_mesh_array[resource_mesh_triangle]);
    // njin_res_mesh_array[resource_mesh_squab].vao = x->meshes.data[0].vao;
    // njin_res_mesh_array[resource_mesh_squab].indices = x->meshes.data[0].indices.data;
    // njin_res_mesh_array[resource_mesh_squab].indices_count = x->meshes.data[0].indices.length;
    // njin_res_mesh_array[resource_mesh_squab].vertices = (f32 *)x->meshes.data[0].vertices.data->pos;
    // njin_res_mesh_array[resource_mesh_squab].vertices_count = x->meshes.data[0].vertices.length;
    // MeshVAOGen(&njin_res_mesh_array->MeshVAOArray[resource_mesh_crag], &njin_res_mesh_array[resource_mesh_crag]);
    // for (i32 meshiter = 0; meshiter < resource_mesh_count; ++meshiter) {
    //     njin_res_mesh_array[resource_mesh_wall] = sops_mesh_initialize(wall_vertices, sizeofarray(wall_vertices), wall_indices, sizeofarray(wall_indices));
    //     MeshVAOGen(&MeshVAOArray[resource_mesh_wall], &njin_res_mesh_array[resource_mesh_wall]);
    // }
    printTimingEnd("meshes");

    // $textures
    printTimingStart();
    njinTexture texture = {};
    shops_texture_load_png(&texture, "resources/textures/enemy_diffuse_128.png", &njin_res_tex_array[resource_tex_GanfaulDiff]);
    shops_texture_load_png(&texture, "resources/textures/hero_diffuse_128.png", &njin_res_tex_array[resource_tex_GanfaulHumanDiff]);
    shops_texture_load_png(&texture, "resources/textures/Ganfaul_specular_256.png", &njin_res_tex_array[resource_tex_GanfaulSpec]);
    shops_texture_load_png(&texture, "resources/textures/stone_desat_128.png", &njin_res_tex_array[resource_tex_stone]);
    shops_texture_load_png(&texture, "resources/textures/white.png", &njin_res_tex_array[resource_tex_white]);
    shops_texture_load_png(&texture, "resources/textures/grey.png", &njin_res_tex_array[resource_tex_grey]);
    shops_texture_load_png(&texture, "resources/textures/black.png", &njin_res_tex_array[resource_tex_black]);
    shops_texture_load_png(&texture, "resources/textures/blueish.png", &njin_res_tex_array[resource_tex_blueish]);
    shops_texture_load_png(&texture, "resources/textures/blue.png", &njin_res_tex_array[resource_tex_blue]);
    shops_texture_load_png(&texture, "resources/textures/red.png", &njin_res_tex_array[resource_tex_red]);
    shops_texture_load_png(&texture, "resources/textures/precast_stone.png", &njin_res_tex_array[resource_tex_checkerfloor]);
    shops_texture_load_png(&texture, "resources/textures/checker.png", &njin_res_tex_array[resource_tex_checker]);
    shops_texture_load_png(&texture, "resources/textures/checkerfloorSpec.png", &njin_res_tex_array[resource_tex_checkerSpec]);
    shops_texture_load_png(&texture, "resources/textures/angel_diffuse_128.png", &njin_res_tex_array[resource_tex_angel]);
    shops_texture_load_png(&texture, "resources/textures/angel_specular_128.png", &njin_res_tex_array[resource_tex_angelSpec]);
    shops_texture_load_png(&texture, "resources/textures/button_trait.png", &njin_res_tex_array[resource_gui_button_trait]);
    shops_texture_load_png(&texture, "resources/textures/button_attack.png", &njin_res_tex_array[resource_gui_button_attack]);
    shops_texture_load_png(&texture, "resources/textures/button_power.png", &njin_res_tex_array[resource_gui_button_power]);
    shops_texture_load_png(&texture, "resources/textures/button_special.png", &njin_res_tex_array[resource_gui_button_special]);
    shops_texture_load_png(&texture, "resources/textures/button_defense.png", &njin_res_tex_array[resource_gui_button_defense]);
    shops_texture_load_png(&texture, "resources/textures/button_ultimate.png", &njin_res_tex_array[resource_gui_button_ultimate]);
    shops_texture_load_png(&texture, "resources/textures/button_Blink_29_icon.png", &njin_res_tex_array[resource_gui_button_dash]);
    shops_texture_load_png(&texture, "resources/textures/button_Degen_Aura_icon.png", &njin_res_tex_array[resource_gui_button_interact]);
    shops_texture_load_png(&texture, "resources/textures/button_Dark_Pact_icon.png", &njin_res_tex_array[resource_tex_squabDiff]);
    shops_texture_load_png(&texture, "resources/textures/angel_diffuse_alter_1024.png", &njin_res_tex_array[resource_tex_angel_alter]);
    shops_texture_load_png(&texture, "resources/textures/fx_sprite_shockwave.png", &njin_res_tex_array[resource_tex_fx_sprite_shockwave]);
    shops_texture_load_png(&texture, "resources/textures/lucie-travaux-alpha-texture.png", &njin_res_tex_array[resource_tex_slash]);
    shops_texture_load_png(&texture, "resources/textures/NeoColor.png", &njin_res_tex_array[resource_tex_neo]);
    // shops_texture_load_png(&texture, "resources/textures/Guts.png", &njin_res_tex_array[resource_tex_guts]);
    // neo-assets
    shops_texture_load_png(&texture, "resources/gui/gui_atlas.png", &njin_res_tex_array[resource_tex_gui_atlas]);
    shops_texture_load_png(&texture, "resources/wall/tex/wall_diffuse.png", &njin_res_tex_array[resource_tex_wall]);
    shops_texture_load_png(&texture, "resources/column/tex/column_diffuse.png", &njin_res_tex_array[resource_tex_column]);
    shops_texture_load_png(&texture, "resources/Goat/tex/Goat_diffuse.png", &njin_res_tex_array[resource_tex_guts]);
    shops_texture_load_png(&texture, "resources/taurus/tex/taurus_diffuse.png", &njin_res_tex_array[resource_tex_taurus]);
    shops_texture_load_png_mask(&texture, "resources/landscape/texture/mask.0.png", &njin_res_tex_array[resource_tex_landscape_mask]);
    printTimingEnd("textures");

    // $shaders
    printTimingStart();
    shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_gui].id, "resources/shaders/gui.vert.glsl", "resources/shaders/gui.frag.glsl");
    njin_res_shader_array[resource_shader_gui].uniforms = *Map_i32_create(&memory->permanent);
    njin_res_shader_array[resource_shader_gui].name = "gui";
    shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_action].id, "resources/shaders/gui.vert.glsl", "resources/shaders/action.frag.glsl");
    njin_res_shader_array[resource_shader_action].uniforms = *Map_i32_create(&memory->permanent);
    njin_res_shader_array[resource_shader_action].name = "action";
    shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_unlit].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/unlit.frag.glsl");
    njin_res_shader_array[resource_shader_unlit].uniforms = *Map_i32_create(&memory->permanent);
    njin_res_shader_array[resource_shader_unlit].name = "unlit";
    shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_light].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/light.frag.glsl");
    njin_res_shader_array[resource_shader_light].uniforms = *Map_i32_create(&memory->permanent);
    njin_res_shader_array[resource_shader_light].name = "light";
    // shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_skin].id, "resources/shaders/skin.vert.glsl", "resources/shaders/light_mix.frag.glsl");
    shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_skin].id, "resources/shaders/skin.vert.glsl", "resources/shaders/light.frag.glsl");
    njin_res_shader_array[resource_shader_skin].uniforms = *Map_i32_create(&memory->permanent);
    njin_res_shader_array[resource_shader_skin].name = "skin";
    shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_skin_enemy].id, "resources/shaders/skin.vert.glsl", "resources/shaders/light_mix_enemy.frag.glsl");
    njin_res_shader_array[resource_shader_skin_enemy].uniforms = *Map_i32_create(&memory->permanent);
    njin_res_shader_array[resource_shader_skin_enemy].name = "skin_enemy";
    shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_skinunlit].id, "resources/shaders/skin.vert.glsl", "resources/shaders/unlit.frag.glsl");
    njin_res_shader_array[resource_shader_skinunlit].uniforms = *Map_i32_create(&memory->permanent);
    njin_res_shader_array[resource_shader_skinunlit].name = "skin_unlit";
    shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_fx_sprite].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/fx_sprite.frag.glsl");
    njin_res_shader_array[resource_shader_fx_sprite].uniforms = *Map_i32_create(&memory->permanent);
    njin_res_shader_array[resource_shader_fx_sprite].name = "fx_sprite";
    shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_fx_slash].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/fx_slash.frag.glsl");
    njin_res_shader_array[resource_shader_fx_slash].uniforms = *Map_i32_create(&memory->permanent);
    njin_res_shader_array[resource_shader_fx_slash].name = "fx_slash";
    shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_imgui].id, "resources/shaders/imgui.vert.glsl", "resources/shaders/imgui.frag.glsl");
    njin_res_shader_array[resource_shader_imgui].uniforms = *Map_i32_create(&memory->permanent);
    njin_res_shader_array[resource_shader_imgui].name = "imgui";
    // shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_fs_triangle].id, "resources/shaders/fs_triangle.vert.glsl", "resources/shaders/sobel.frag.glsl");
    // njin_res_shader_array[resource_shader_fs_triangle].uniforms = *Map_i32_create(&memory->permanent);
    // njin_res_shader_array[resource_shader_fs_triangle].name = "fs_triangle";
    shops_shader_create(&memory->transient, &njin_res_shader_array[resource_shader_landscape].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/splat.frag.glsl");
    njin_res_shader_array[resource_shader_landscape].uniforms = *Map_i32_create(&memory->permanent);
    njin_res_shader_array[resource_shader_landscape].name = "landscape";
    // texture units config
    glUseProgram(njin_res_shader_array[resource_shader_unlit].id);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_unlit], "uTexture"), 0);
    glUseProgram(njin_res_shader_array[resource_shader_light].id);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "material.diffusemap"), 0);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "material.specularmap"), 1);
    glUseProgram(njin_res_shader_array[resource_shader_skin].id);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "material.diffusemap"), 0);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "material.specularmap"), 1);
    glUseProgram(njin_res_shader_array[resource_shader_skin_enemy].id);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin_enemy], "material.diffusemap"), 0);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin_enemy], "material.specularmap"), 1);
    glUseProgram(njin_res_shader_array[resource_shader_landscape].id);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "uTex0"), 0);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "uTex1"), 1);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "uTex2"), 2);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "uMask"), 3);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "material.diffusemap"), 4);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "material.specularmap"), 5);
    glUseProgram(njin_res_shader_array[resource_shader_imgui].id);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_imgui], "u_tex"), 0);

    // $UBOs
    glGenBuffers(1, &ubo_mvp);
    glBindBuffer(GL_UNIFORM_BUFFER, ubo_mvp);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(uniform_mvp), NULL, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
    glBindBufferBase(GL_UNIFORM_BUFFER, uniform_mvp_binding, ubo_mvp);
    // _Static_assert(sizeof(uniform_mvp) == 3 * sizeof(mat4s), "mvp size mismatch");

    glGenBuffers(1, &ubo_bones);
    glBindBuffer(GL_UNIFORM_BUFFER, ubo_bones);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(uniform_bones), NULL, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
    glBindBufferBase(GL_UNIFORM_BUFFER, uniform_bones_binding, ubo_bones);
    // _Static_assert(sizeof(uniform_mvp) == 3 * sizeof(mat4s), "mvp size mismatch");

    printTimingEnd("shaders");

}

bool frustum_sphere_test(vec4s position, f32 radius, vec4s frustum_planes[6]) {
    for(i32 i = 0; i < 6; ++i) {
        vec4s p = frustum_planes[i];
        f32 distance = glms_vec4_dot(position, (vec4s){p.x, p.y, p.z}) + p.w;
        if(distance < -radius) {
            return false;
        }
    }
    return true;
}

void njin_fbo_scene_create(GLuint* fbo, GLuint* colorTex, GLuint* normalTex, GLuint* depthTex, int W, int H) {
    glGenFramebuffers(1, fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, *fbo);

    glGenTextures(1, colorTex);
    glBindTexture(GL_TEXTURE_2D, *colorTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *colorTex, 0);

    glGenTextures(1, normalTex);
    glBindTexture(GL_TEXTURE_2D, *normalTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, W, H, 0, GL_RGB, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, *normalTex, 0);

    glGenTextures(1, depthTex);
    glBindTexture(GL_TEXTURE_2D, *depthTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, W, H, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, *depthTex, 0);

    GLenum bufs[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
    glDrawBuffers(2, bufs);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        fprintf(stderr, "Scene FBO incomplete!\n");
        __debugbreak();
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void destroySceneFBO(GLuint* fbo, GLuint* colorTex, GLuint* normalTex, GLuint* depthTex) {
    if (*colorTex) glDeleteTextures(1, colorTex);
    if (*normalTex) glDeleteTextures(1, normalTex);
    if (*depthTex) glDeleteTextures(1, depthTex);
    if (*fbo) glDeleteFramebuffers(1, fbo);
    *fbo = *colorTex = *normalTex = *depthTex = 0;
}

void njin_input_process(njin_memory *memory, njin_clocks game_clocks, njin_input *input) {
    //--------------------------------------------------------------------------------------------------- 
    // $input
    //--------------------------------------------------------------------------------------------------- 
    guiops_input_update_from_njin(&ui_input, input);
    // run only on index zero (which is keyboard)
    world.archetype_dynamic->game_component.velocities.data[EntityHero].x = 0.f;
    world.archetype_dynamic->game_component.velocities.data[EntityHero].z = 0.f;
    const f32 speed = world.archetype_dynamic->game_component.speeds.data[EntityHero];
    // controllerindex[0] is keyboard, 1..4 is controllers
    for (i32 controllerindex = 1; controllerindex < sizeofarray(input->Controllers); ++controllerindex) {
        if (input->Controllers[controllerindex].IsAnalogue && input->Controllers[controllerindex].IsConnected) {
            // attackstimulus[EntityHero] = input->Controllers[controllerindex].RightShoulder.ended_down;
            vec3s rotated_input = (vec3s){input->Controllers[controllerindex].StickAverage.x, 0.f, input->Controllers[controllerindex].StickAverage.z};
            // log("{%f, %f, %f}", rotated_input.x, rotated_input.y, rotated_input.z);
            rotated_input.z *= -1.f;
            rotated_input = glms_vec3_rotate(rotated_input, glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
            // world.archetype_dynamic->game_component.velocities.data[EntityHero].x = input->Controllers[controllerindex].StickAverage.x * speed;
            // world.archetype_dynamic->game_component.velocities.data[EntityHero].z = input->Controllers[controllerindex].StickAverage.z * speed;
            world.archetype_dynamic->game_component.velocities.data[EntityHero].x = rotated_input.x * speed * game_clocks.deltatime;
            world.archetype_dynamic->game_component.velocities.data[EntityHero].z = rotated_input.z * speed * game_clocks.deltatime;
        }
    }
    // this would have to be remapped to WASD if different buttons are to be used on the controller
    if (input->Controllers[0].Left.ended_down) {
        world.archetype_dynamic->game_component.velocities.data[EntityHero].x = -speed * game_clocks.deltatime;
    }
    if (input->Controllers[0].Right.ended_down) {
        world.archetype_dynamic->game_component.velocities.data[EntityHero].x = speed * game_clocks.deltatime;
    }
    if (input->Controllers[0].Up.ended_down) {
        world.archetype_dynamic->game_component.velocities.data[EntityHero].z = -speed * game_clocks.deltatime;
    }
    if (input->Controllers[0].Down.ended_down) {
        world.archetype_dynamic->game_component.velocities.data[EntityHero].z = speed * game_clocks.deltatime;
    }
    // BUG: fix this to work with controller, maybe switch between kb/ctrlr mode or just make two separate modes that we switch between
    // world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = input->Controllers[0].RightShoulder.ended_down;

    world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionNone;
    // mouse
    if (input->MouseButtons[mouse_left].ended_down) {
        world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionMain;
    }
    if (input->MouseButtons[mouse_right].ended_down) {
        world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionPower;
    }
    // keyboard/controller
    if (AllInputControllersKeyBoolTest(RightShoulder)) { // R
        world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionUltimate;
    } 
    if (AllInputControllersKeyBoolTest(LeftShoulder)) { // Q
        world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionTrait;
    } 
    if (AllInputControllersKeyBoolTest(A)) { // Space
        world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionDash;
    } 
    if (AllInputControllersKeyBoolTest(B)) { // LShift
        world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionDefense;
    } 
    if (AllInputControllersKeyBoolTest(X)) { // LeftClick
        world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionMain;
    } 
    if (AllInputControllersKeyBoolTest(Y)) { // E
        world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionSpecial;
    }
    if (njin_input_pressed(input->Controllers[0].Start) || njin_input_pressed(input->Controllers[1].Start)) {
        if (gameplay_data.is_paused) {
            gameplay_data.is_paused = false;
        } else {
            gameplay_data.is_paused = true;
        }
    }
    if (AllInputControllersKeyBoolTest(Back)) {
        gops_world_reload(memory, &world, gameplay_data.level_id);
    }
    if (AllInputControllersKeyAnalogueTest(LeftTrigger)) {
        world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionInteract;
    }
    if (AllInputControllersKeyAnalogueTest(RightTrigger)) {
        world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionPower;
    }
    // if (last_stimulus == world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero]) {
    if (last_stimulus != ActionNone) {
        // printf("proc'd stimulus\n");
        world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionNone;
        // if (down_time >= 0.f) {
        //     world.archetype_dynamic->actionstate.action_states.data[EntityHero] = ActionNone;
        // }
    }
    // down_time -= game_clocks.fixedtimestep;

    // log(game_log, "LeftTrigger = %d\n", input->Controllers[0].LeftTrigger);
    // log(game_log, "RightTrigger = %d\n", input->Controllers[0].RightTrigger);
    // in case of keyboard input for movement
    if (glms_vec4_norm(world.archetype_dynamic->game_component.velocities.data[EntityHero]) > 0.f && (input->Controllers[0].Left.ended_down || input->Controllers[0].Right.ended_down || input->Controllers[0].Up.ended_down || input->Controllers[0].Down.ended_down)) {
        vec4s hero_velocity = world.archetype_dynamic->game_component.velocities.data[EntityHero];
        vec3s rotation = glms_vec3_rotate((vec3s){hero_velocity.x, hero_velocity.y, hero_velocity.z}, glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
        world.archetype_dynamic->game_component.velocities.data[EntityHero] = (vec4s){rotation.x, rotation.y, rotation.z};
    }
    // log("%f, %f, %f", world.archetype_dynamic->game_component.velocities.data[0].x, world.archetype_dynamic->game_component.velocities.data[0].y, world.archetype_dynamic->game_component.velocities.data[0].z);

}

void njin_update_level(njin_memory *memory, njin_clocks game_clocks, njin_input *input, njin_viewport game_viewport, njin_log *game_log) {
    //--------------------------------------------------------------------------------------------------- 
    // $update
    //--------------------------------------------------------------------------------------------------- 
    // $ai
    //---------------------------------------------------------------------------------------------------
    //// // result = amplitude * sin(period * (x + phase)) + vertical
    //// f32 period = (2.f * Pi) / 8;
    //// f32 result = sin(game_clocks.timeelapsed * 0.001 * period) * world.archetype_dynamic->game_component.speeds.data[EntityEnemy0] * game_clocks.deltatime;
    //// world.archetype_dynamic->game_component.velocities.data[EntityEnemy0].x = result;
    //// // printf("result = %f\n", result);
    //// // printf("timeel= %llu\n", game_clocks.timeelapsed);
    //// // printf("EntityHero vel = {%f, %f, %f}\n", world.archetype_dynamic->game_component.velocities.data[EntityHero].x, game_component->velocities.data[EntityHero].y, game_component->velocities.data[EntityHero].z);
    //// // rot += 0.1f;
    //// static f32 val;
    //// val += 1.0f;
    //// // world.archetype_dynamic->game_component.rotations.data[EntityEnemy0].x = glm_rad(val);
    //// // world.archetype_dynamic->game_component.rotations.data[EntityEnemy0].y = glm_rad(val);
    //// // world.archetype_dynamic->game_component.rotations.data[EntityEnemy0].z = glm_rad(val);
    #if 0
    f32 const enemy_aggro_radius = 1.f;
    #else
    f32 const enemy_aggro_radius = 1000.f;
    #endif
    f32 const enemy_attack_range = 2.f;
    f32 const enemy_return_satisfied_distance = 1.f;
    for (i32 i = 1; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        vec4s hero_pos = world.archetype_dynamic->game_component.positions.data[EntityHero];
        vec4s enemy_pos = world.archetype_dynamic->game_component.positions.data[i];
        vec4s enemy_to_hero = glms_vec4_sub(hero_pos, enemy_pos);
        f32 distance_enemy_to_hero = glms_vec4_norm(enemy_to_hero);
        if (distance_enemy_to_hero < enemy_aggro_radius) {
            vec4s enemy_to_hero_direction = glms_vec4_normalize(enemy_to_hero);
            world.archetype_dynamic->game_component.velocities.data[i] = enemy_to_hero_direction;
            if (distance_enemy_to_hero < enemy_attack_range) {
                world.archetype_dynamic->actionstate.action_stimulus.data[i] = ActionMain;
            } else {
                world.archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
            }
        } else {
            vec4s enemy_to_initpos = glms_vec4_sub(archetype_dynamic_initial_positions[i], enemy_pos);
            if (glms_vec4_norm(enemy_to_initpos) < enemy_return_satisfied_distance) {
                world.archetype_dynamic->game_component.velocities.data[i] = (vec4s){0.f};
            } else {
                vec4s enemy_to_initpos_dir = glms_vec4_normalize(enemy_to_initpos);
                world.archetype_dynamic->game_component.velocities.data[i] = enemy_to_initpos_dir;
            }
        }
    }

    // world.archetype_dynamic->actionstate.action_stimulus.data[EntityEnemy2] = true;

    // $statemachine
    //---------------------------------------------------------------------------------------------------
    // log(game_log, "animationduration[punch] %f", njin_res_anim_array[resource_anim_main].duration);
    // log(game_log, "animationduration[idle] %f", njin_res_anim_array[resource_anim_idle].duration);
    // log(game_log, "animationduration[shout] %f", animationShout->duration);
    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        // $statmachineinputs
        f32 const speed = glms_vec4_norm(glms_vec4_normalize(world.archetype_dynamic->game_component.velocities.data[i]));
        // log(game_log, "speed[%d] = %f", i, speed);
        if (speed == 0.f && world.archetype_dynamic->actionstate.action_in_flight.data[i] == ActionNone) {
            world.archetype_dynamic->actionstate.anim_states.data[i] = StateIdle;
            world.archetype_dynamic->actionstate.action_states.data[i] = ActionNone;
        }
        if (speed > 0.f && world.archetype_dynamic->actionstate.action_in_flight.data[i] == ActionNone) {
            world.archetype_dynamic->actionstate.anim_states.data[i] = StateRun;
            world.archetype_dynamic->actionstate.action_states.data[i] = ActionNone;
        }
        // world.archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
        // world.archetype_dynamic->actionstate.action_states.data[i] = world.archetype_dynamic->actionstate.action_stimulus.data[i];
        switch (world.archetype_dynamic->actionstate.action_stimulus.data[i]) {
            case ActionMain: {
                if (world.archetype_dynamic->actionstate.action_main_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    world.archetype_dynamic->actionstate.action_states.data[i] = world.archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionSpecial: {
                if (world.archetype_dynamic->actionstate.action_special_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    world.archetype_dynamic->actionstate.action_states.data[i] = world.archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionDefense: {
                if (world.archetype_dynamic->actionstate.action_defense_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    world.archetype_dynamic->actionstate.action_states.data[i] = world.archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionDash: {
                if (world.archetype_dynamic->actionstate.action_dash_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    world.archetype_dynamic->actionstate.action_states.data[i] = world.archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionPower: {
                if (world.archetype_dynamic->actionstate.action_power_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    world.archetype_dynamic->actionstate.action_states.data[i] = world.archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionTrait: {
                if (world.archetype_dynamic->actionstate.action_trait_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    world.archetype_dynamic->actionstate.action_states.data[i] = world.archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionInteract: {
                if (world.archetype_dynamic->actionstate.action_interact_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    world.archetype_dynamic->actionstate.action_states.data[i] = world.archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionUltimate: {
                if (world.archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    world.archetype_dynamic->actionstate.action_states.data[i] = world.archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            default: {
            } break;
        }
        // $animationstatmachine
        switch (world.archetype_dynamic->actionstate.anim_states.data[i]) {
            case StateIdle: {
                if (world.archetype_dynamic->actionstate.anim_state_initialized.data[i] != StateIdle) {
                    world.archetype_dynamic->actionstate.anim_state_initialized.data[i] = StateIdle;
                    world.archetype_dynamic->actionstate.animators.data[i].current_animation = &njin_res_anim_array[resource_anim_goat_idle];
                    world.archetype_dynamic->actionstate.animators.data[i].current_animation_time = njin_res_anim_array[resource_anim_goat_idle].duration;
                }
                world.archetype_dynamic->actionstate.can_move.data[i] = true;
                world.archetype_dynamic->actionstate.can_rotate.data[i] = true;
                // log("[%d]state:idle          ", i);
            } break;
            case StateRun: {
                if (world.archetype_dynamic->actionstate.anim_state_initialized.data[i] != StateRun) {
                    world.archetype_dynamic->actionstate.anim_state_initialized.data[i] = StateRun;
                    world.archetype_dynamic->actionstate.animators.data[i].current_animation = &njin_res_anim_array[resource_anim_goat_run];
                    world.archetype_dynamic->actionstate.animators.data[i].current_animation_time = njin_res_anim_array[resource_anim_goat_run].duration;
                }
                world.archetype_dynamic->actionstate.can_move.data[i] = true;
                world.archetype_dynamic->actionstate.can_rotate.data[i] = true;
                // log("[%d]state:run           ", i);
           } break;
            case StateAction: {
                if (world.archetype_dynamic->actionstate.anim_state_initialized.data[i] != StateAction) {
                    world.archetype_dynamic->actionstate.anim_state_initialized.data[i] = StateAction;
                    switch (world.archetype_dynamic->actionstate.action_stimulus.data[i]) {
                        case ActionMain: {
                            if (world.archetype_dynamic->actionstate.action_main_cooldown.data[i] <= 0.f) {
                                world.archetype_dynamic->actionstate.action_states.data[i] = ActionMain;
                                gops_action_component_integrate(i, &world.archetype_dynamic->actionstate, ActionMain);
                                world.archetype_dynamic->actionstate.action_main_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonAttack];
                                world.archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                if (i == 0) {
                                    gops_archetype_slash_setup(world.archetype_slash, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
                                } else {
                                    gops_archetype_slash_setup(world.archetype_slash, i, resource_mesh_slashp, resource_shader_fx_slash, resource_tex_slash, slashu_timing);
                                }
                                // gops_archetype_slash_setup(world.archetype_slash, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
                                world.archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(game_log, "EntityHero: ActionMain: %d proc", world.archetype_dynamic->actionstate.action_states.data[EntityHero]);
                                // note(ibrahim): speed = 0 in case action needs to stop pushing
                                // world.archetype_dynamic->game_component.speeds.data[i] = 0.f;
                            }
                            // world.archetype_dynamic->actionstate.action_states.data[i] = ActionMain;
                            // gops_action_component_integrate(i, &world.archetype_dynamic->actionstate, ActionMain);
                            // log("[%d]actionstate:actionprimary ", i);
                        } break;
                        case ActionSpecial: {
                            if (world.archetype_dynamic->actionstate.action_special_cooldown.data[i] <= 0.f) {
                                world.archetype_dynamic->actionstate.action_states.data[i] = ActionSpecial;
                                gops_action_component_integrate(i, &world.archetype_dynamic->actionstate, ActionSpecial);
                                world.archetype_dynamic->actionstate.action_special_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonSpecial];
                                world.archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                // log(game_log, "EntityHero: ActionSpecial: %d proc", world.archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // world.archetype_dynamic->actionstate.action_states.data[i] = ActionSpecial;
                            // gops_action_component_integrate(i, &world.archetype_dynamic->actionstate, ActionSpecial);
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDefense: {
                            if (world.archetype_dynamic->actionstate.action_defense_cooldown.data[i] <= 0.f) {
                                world.archetype_dynamic->actionstate.action_states.data[i] = ActionDefense;
                                gops_action_component_integrate(i, &world.archetype_dynamic->actionstate, ActionDefense);
                                world.archetype_dynamic->actionstate.action_defense_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonDefense];
                                world.archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                gops_archetype_slash_setup(world.archetype_slash, i, resource_mesh_slashf, resource_shader_fx_slash, resource_tex_slash, slashf_timing);
                                world.archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(game_log, "EntityHero: ActionDefense: %d proc", world.archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDash: {
                            if (world.archetype_dynamic->actionstate.action_dash_cooldown.data[i] <= 0.f) {
                                // printf("I just executed action_dash_cooldown!");
                                world.archetype_dynamic->actionstate.action_states.data[i] = ActionDash;
                                gops_action_component_integrate(i, &world.archetype_dynamic->actionstate, ActionDash);
                                world.archetype_dynamic->actionstate.action_dash_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonDash];
                                world.archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                // log(game_log, "EntityHero: ActionDash: %d proc", world.archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionPower: {
                            if (world.archetype_dynamic->actionstate.action_power_cooldown.data[i] <= 0.f) {
                                world.archetype_dynamic->actionstate.action_states.data[i] = ActionPower;
                                gops_action_component_integrate(i, &world.archetype_dynamic->actionstate, ActionPower);
                                world.archetype_dynamic->actionstate.action_power_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonPower];
                                world.archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                gops_archetype_slash_setup(world.archetype_slash, i, resource_mesh_slashp, resource_shader_fx_slash, resource_tex_slash, slashp_timing);
                                world.archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(game_log, "EntityHero: ActionPower: %d proc", world.archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionTrait: {
                            if (world.archetype_dynamic->actionstate.action_trait_cooldown.data[i] <= 0.f) {
                                world.archetype_dynamic->actionstate.action_states.data[i] = ActionTrait;
                                gops_action_component_integrate(i, &world.archetype_dynamic->actionstate, ActionTrait);
                                world.archetype_dynamic->actionstate.action_trait_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonTrait];
                                world.archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                world.archetype_sprite->is_active.data[i] = true;
                                gops_archetype_slash_setup(world.archetype_slash, i, resource_mesh_slasht, resource_shader_fx_slash, resource_tex_slash, slasht_timing);
                                world.archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(game_log, "EntityHero: ActionTrait: %d proc", world.archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionInteract: {
                            if (world.archetype_dynamic->actionstate.action_interact_cooldown.data[i] <= 0.f) {
                                world.archetype_dynamic->actionstate.action_states.data[i] = ActionInteract;
                                gops_action_component_integrate(i, &world.archetype_dynamic->actionstate, ActionInteract);
                                world.archetype_dynamic->actionstate.action_interact_cooldown.data[i] = 10.f;
                                world.archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                // log(game_log, "EntityHero: ActionInteract: %d proc", world.archetype_dynamiworld.archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionUltimate: {
                            if (world.archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] <= 0.f) {
                                world.archetype_dynamic->actionstate.action_states.data[i] = ActionUltimate;
                                gops_action_component_integrate(i, &world.archetype_dynamic->actionstate, ActionUltimate);
                                world.archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonUltimate];
                                world.archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                gops_archetype_slash_setup(world.archetype_slash, i, resource_mesh_slashu, resource_shader_fx_slash, resource_tex_slash, slashu_timing);
                                world.archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(game_log, "EntityHero: ActionUltimate: %d proc", world.archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionNone: {
                            world.archetype_dynamic->actionstate.action_states.data[i] = ActionNone;
                            // warning! test this case
                            // world.archetype_dynamic->actionstate.action_states.data[i] = ActionNone;
                            // log("[%d]actionstate:actionnone    ", i);
                        } break;
                        default: {
                        } break;
                    }
                }
                if (world.archetype_dynamic->actionstate.action_states.data[i] != world.archetype_dynamic->actionstate.action_stimulus.data[i]) {
                    world.archetype_dynamic->actionstate.action_in_flight.data[i] = world.archetype_dynamic->actionstate.action_states.data[i];
                }
                // log(game_log, "[%d]state:action        ", i);
            } break;
            default: {
            } break;
        }
    }
    // log action_states
    // log(game_log, "[EntityHero]");
    // log(game_log, "action_stimulus: %d", world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero]);
    // log(game_log, "action_states: %d", world.archetype_dynamic->actionstate.action_states.data[EntityHero]);
    // log(game_log, "action_in_flight: %d", world.archetype_dynamic->actionstate.action_in_flight.data[EntityHero]);
    // log(game_log, "action_actuated: %d", world.archetype_dynamic->actionstate.action_actuated.data[EntityHero]);
    // log(game_log, "animation_time: %f", world.archetype_dynamic->actionstate.animation_time.data[EntityHero]);
    // log(game_log, "animation_reset: %f", world.archetype_dynamic->actionstate.animation_reset.data[EntityHero]);
    // log(game_log, "action_time: %f", world.archetype_dynamic->actionstate.action_time.data[EntityHero]);
    // log(game_log, "action_reset: %f", world.archetype_dynamic->actionstate.action_reset.data[EntityHero]);
    // log(game_log, "currentanimation_time: %f", world.archetype_dynamic->actionstate.animators.data[EntityHero].current_animation_time);
    // log(game_log, "+-------------------------+");

    // $advancetimers
    //---------------------------------------------------------------------------------------------------
    // for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
    //     if (world.archetype_dynamic->actionstate.action_in_flight.data[i] > ActionNone) {
    //         world.archetype_dynamic->actionstate.animation_time.data[i] += game_clocks.deltatime;
    //         world.archetype_dynamic->actionstate.action_time.data[i] += game_clocks.deltatime;
    //     }
    // }

    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        switch (world.archetype_dynamic->actionstate.action_in_flight.data[i]) {
            case ActionNone: {
            } break;
            case ActionMain: {
                // if (world.archetype_dynamic->actionstate.action_main_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.animation_time.data[i] += game_clocks.deltatime;
                    world.archetype_dynamic->actionstate.action_time.data[i] += game_clocks.deltatime;
                // }
            } break;
            case ActionSpecial: {
                // if (world.archetype_dynamic->actionstate.action_special_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.animation_time.data[i] += game_clocks.deltatime;
                    world.archetype_dynamic->actionstate.action_time.data[i] += game_clocks.deltatime;
                // }
            } break;
            case ActionDefense: {
                // if (world.archetype_dynamic->actionstate.action_defense_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.animation_time.data[i] += game_clocks.deltatime;
                    world.archetype_dynamic->actionstate.action_time.data[i] += game_clocks.deltatime;
                // }
            } break;
            case ActionDash: {
                // if (world.archetype_dynamic->actionstate.action_dash_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.animation_time.data[i] += game_clocks.deltatime;
                    world.archetype_dynamic->actionstate.action_time.data[i] += game_clocks.deltatime;
                // }
            } break;
            case ActionPower: {
                // if (world.archetype_dynamic->actionstate.action_power_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.animation_time.data[i] += game_clocks.deltatime;
                    world.archetype_dynamic->actionstate.action_time.data[i] += game_clocks.deltatime;
                // }
            } break;
            case ActionTrait: {
                // if (world.archetype_dynamic->actionstate.action_trait_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.animation_time.data[i] += game_clocks.deltatime;
                    world.archetype_dynamic->actionstate.action_time.data[i] += game_clocks.deltatime;
                // }
            } break;
            case ActionUltimate: {
                // if (world.archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.animation_time.data[i] += game_clocks.deltatime;
                    world.archetype_dynamic->actionstate.action_time.data[i] += game_clocks.deltatime;
                // }
            } break;
            case ActionInteract: {
                // if (world.archetype_dynamic->actionstate.action_interact_cooldown.data[i] == 0.f) {
                    world.archetype_dynamic->actionstate.animation_time.data[i] += game_clocks.deltatime;
                    world.archetype_dynamic->actionstate.action_time.data[i] += game_clocks.deltatime;
                // }
            } break;
            case ActionCount: {
                __debugbreak();
            } break;
        }
    }
    // log cooldowns
    // log(game_log, "state:action[%d]        ", world.archetype_dynamic->actionstate.action_states.data[0]);
    // log(game_log, "EntityHero: main = %f", world.archetype_dynamic->actionstate.action_main_cooldown.data[0]);
    // log(game_log, "EntityHero: special = %f", world.archetype_dynamic->actionstate.action_special_cooldown.data[0]);
    // log(game_log, "EntityHero: defense = %f", world.archetype_dynamic->actionstate.action_defense_cooldown.data[0]);
    // log(game_log, "EntityHero: dash = %f", world.archetype_dynamic->actionstate.action_dash_cooldown.data[0]);
    // log(game_log, "EntityHero: power = %f", world.archetype_dynamic->actionstate.action_power_cooldown.data[0]);
    // log(game_log, "EntityHero: trait = %f", world.archetype_dynamic->actionstate.action_trait_cooldown.data[0]);
    // log(game_log, "EntityHero: ultimate = %f", world.archetype_dynamic->actionstate.action_ultimate_cooldown.data[0]);
    // log(game_log, "EntityHero: interact = %f", world.archetype_dynamic->actionstate.action_interact_cooldown.data[0]);
    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        world.archetype_dynamic->actionstate.action_main_cooldown.data[i]  = glm_clamp(world.archetype_dynamic->actionstate.action_main_cooldown.data[i] - game_clocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonAttack]);
        world.archetype_dynamic->actionstate.action_special_cooldown.data[i] = glm_clamp(world.archetype_dynamic->actionstate.action_special_cooldown.data[i] - game_clocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonSpecial]);
        world.archetype_dynamic->actionstate.action_defense_cooldown.data[i] = glm_clamp(world.archetype_dynamic->actionstate.action_defense_cooldown.data[i] - game_clocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDefense]);
        world.archetype_dynamic->actionstate.action_dash_cooldown.data[i] = glm_clamp(world.archetype_dynamic->actionstate.action_dash_cooldown.data[i] - game_clocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDash]);
        world.archetype_dynamic->actionstate.action_power_cooldown.data[i] = glm_clamp(world.archetype_dynamic->actionstate.action_power_cooldown.data[i] - game_clocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonPower]);
        world.archetype_dynamic->actionstate.action_trait_cooldown.data[i] = glm_clamp(world.archetype_dynamic->actionstate.action_trait_cooldown.data[i] - game_clocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonTrait]);
        world.archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] = glm_clamp(world.archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] - game_clocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonUltimate]);
        world.archetype_dynamic->actionstate.action_interact_cooldown.data[i] = glm_clamp(world.archetype_dynamic->actionstate.action_interact_cooldown.data[i] - game_clocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonInteract]);
    }

    // $damage
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        if (world.archetype_dynamic->actionstate.action_in_flight.data[i] > ActionNone) {
            damageProcessType(&memory->permanent, world.archetype_dynamic, i, world.archetype_dynamic->actionstate.action_in_flight.data[i]);
        }
    }

    // if (world.archetype_dynamic->actionstate.action_in_flight.data[EntityHero] == ActionMain) {
    //     printf("hero is action main\n");
    //     __debugbreak();
    // }

    // $reset
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        if (world.archetype_dynamic->actionstate.animation_time.data[i] >= world.archetype_dynamic->actionstate.animation_reset.data[i]) {
            world.archetype_dynamic->actionstate.animation_time.data[i] = 0.f;
            world.archetype_dynamic->actionstate.action_in_flight.data[i] = ActionNone;
            world.archetype_dynamic->actionstate.action_time.data[i] = 0.f;
            world.archetype_dynamic->actionstate.action_actuated.data[i] = false;
            world.archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
            world.archetype_dynamic->actionstate.anim_state_initialized.data[i] = StateCount; // re-run the next state's init, so a chained attack spawns its slash
            // world.archetype_sprite->is_active.data[i] = false;
            // down_time = 1.f;
        }

        f32 action_time = world.archetype_dynamic->actionstate.action_time.data[i];
		f32 action_reset = world.archetype_dynamic->actionstate.action_reset.data[i];
        if ((world.archetype_dynamic->actionstate.action_time.data[i] >= world.archetype_dynamic->actionstate.action_reset.data[i])) {
            world.archetype_dynamic->actionstate.action_time.data[i] = 0.f;
            // world.archetype_dynamic->actionstate.action_actuated.data[i] = false;
        }
    }
    // note(ibrahim): make this for all entities
    last_stimulus = world.archetype_dynamic->actionstate.action_stimulus.data[EntityHero];

    // $death
    //---------------------------------------------------------------------------------------------------
    // log("health[EntityHero] = %f", world.archetype_dynamic->attribstate.health.data[EntityHero]);
    // log("health[EntityEnemy0] = %f", world.archetype_dynamic->attribstate.health.data[1]);
    // log("health[EntityEnemy1] = %f", world.archetype_dynamic->attribstate.health.data[2]);
    // log("health[EntityEnemy2] = %f", world.archetype_dynamic->attribstate.health.data[3]);
    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        // printf("health[%d] = %f\n", i, world.archetype_dynamic->attribstate.health.data[i]);
        if (world.archetype_dynamic->attribstate.health.data[i] == 0.f) {
            world.archetype_dynamic->game_component.positions.data[i] = (vec4s){1000.f, 1000.f, 1000.f};
        }
    }

    i32 enemies_dead_count = 0;
    for (i32 i = 1; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        if (world.archetype_dynamic->attribstate.health.data[i] <= 0.f) {
            enemies_dead_count += 1;
        }
    }
    gameplay_data.enemies_dead = enemies_dead_count;
    log(game_log, "gameplay: level: %d, enemies total: %d, enemies dead: %d", gameplay_data.level_id, gameplay_data.enemies_total, gameplay_data.enemies_dead);

    if (gameplay_data.enemies_dead == gameplay_data.enemies_total) {
        gameplay_data.request_next_level = true;
    }

    // $integration
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        if (world.archetype_dynamic->actionstate.can_move.data[i]) {
            world.archetype_dynamic->game_component.velocities.data[i] = glms_vec4_normalize(world.archetype_dynamic->game_component.velocities.data[i]);
            // printf("delta = %f\n", game_clocks.deltatime);
            // printf("speed = %f\n", world.archetype_dynamic->game_component.speeds.data[i]);
            // printf("speed x delta = %f\n", world.archetype_dynamic->game_component.speeds.data[i] * game_clocks.deltatime);
            world.archetype_dynamic->game_component.velocities.data[i] = glms_vec4_scale(world.archetype_dynamic->game_component.velocities.data[i], world.archetype_dynamic->game_component.speeds.data[i] * game_clocks.deltatime);
            world.archetype_dynamic->game_component.positions.data[i] = glms_vec4_add(world.archetype_dynamic->game_component.positions.data[i], world.archetype_dynamic->game_component.velocities.data[i]);
        }
        if (world.archetype_dynamic->actionstate.can_rotate.data[i]) {
            gameStateSetAngleToVelocity(&world.archetype_dynamic->game_component, i);
        }
        if (world.archetype_dynamic->actionstate.action_in_flight.data[i] == ActionDash) {
        }
    }

    // log(game_log, "EntityHero velocity = %f, %f, %f", world.archetype_dynamic->game_component.velocities.data[EntityHero].x, world.archetype_dynamic->game_component.velocities.data[EntityHero].y, world.archetype_dynamic->game_component.velocities.data[EntityHero].z);
    // log(game_log, "EntityHero rotation = %f, %f, %f", world.archetype_dynamic->game_component.rotations.data[EntityHero].x, world.archetype_dynamic->game_component.rotations.data[EntityHero].y, world.archetype_dynamic->game_component.rotations.data[EntityHero].z);
    if (world.archetype_dynamic->actionstate.action_states.data[EntityHero] == ActionDash) {
        vec3s dash_direction_step = (vec3s){0.f, 0.f, 1.f};
        dash_direction_step = glms_vec3_rotate(dash_direction_step, world.archetype_dynamic->game_component.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dash_direction_step = glms_vec3_normalize(dash_direction_step);
        dash_direction_step = glms_vec3_scale(dash_direction_step, game_clocks.deltatime * 15.f);
        world.archetype_dynamic->game_component.positions.data[EntityHero] = glms_vec4_add(world.archetype_dynamic->game_component.positions.data[EntityHero], (vec4s){dash_direction_step.x, dash_direction_step.y, dash_direction_step.z, 0.f});
    }
    if (world.archetype_dynamic->actionstate.action_states.data[EntityHero] == ActionSpecial) {
        vec3s dash_direction_step = (vec3s){0.f, 0.f, 1.f};
        dash_direction_step = glms_vec3_rotate(dash_direction_step, world.archetype_dynamic->game_component.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dash_direction_step = glms_vec3_normalize(dash_direction_step);
        dash_direction_step = glms_vec3_scale(dash_direction_step, game_clocks.deltatime * 11.f);
        world.archetype_dynamic->game_component.positions.data[EntityHero] = glms_vec4_add(world.archetype_dynamic->game_component.positions.data[EntityHero], (vec4s){dash_direction_step.x, dash_direction_step.y, dash_direction_step.z, 0.f});
    }
    // world.archetype_dynamic->game_component.rotations.data[EntityHero].y;
    logTimingStart();
    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        sops_animator_update_animation(&memory->permanent, &world.archetype_dynamic->actionstate.animators.data[i], &njin_res_modelskin_array[world.archetype_dynamic->gfx_skin_component.skinnedmeshid.data[i]].meshes.data[0], game_clocks.deltatime);
    }
    logTimingEnd(game_log, "sops_animator_update_animation");

    // for (i32 i = 0; i < world.archetype_static->entity_data.entity_length; ++i) {
    //     world.archetype_static->game_component.velocities.data[i] = glms_vec3_normalize(world.archetype_static->game_component.velocities.data[i]);
    //     world.archetype_static->game_component.velocities.data[i] = glms_vec3_scale(world.archetype_static->game_component.velocities.data[i], world.archetype_static->game_component.speeds.data[i] * game_clocks.deltatime);
    //     world.archetype_static->game_component.positions.data[i] = glms_vec3_add(world.archetype_static->game_component.positions.data[i], world.archetype_static->game_component.velocities.data[i]);
    // }

    // $collisions
    //---------------------------------------------------------------------------------------------------
    const i32 max_pass_count = 3;
    for (i32 pass = 0; pass < max_pass_count; ++pass) {
        for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
            for (i32 j = 0; j < world.archetype_static->entity_data.entity_length; ++j) {
                phops_collide(&world.archetype_dynamic->game_component, i, &world.archetype_static->game_component, j);
            }
        }
    }

#define BRUTEFORCE
#ifdef BRUTEFORCE
    logTimingStart();
    for (i32 pass = 0; pass < max_pass_count; ++pass) {
        for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
            for (i32 j = 0; j < world.archetype_dynamic->entity_data.entity_length; ++j) {
                phops_collideCirclesSystem(&world.archetype_dynamic->game_component, i, &world.archetype_dynamic->game_component, j);
            }
        }
    }
    logTimingEnd(game_log, "brute force collisions");
#endif

// #define OPTIMIZED
#ifdef OPTIMIZED
    // static f32 gridtimer = 0.f;
    // static f32 maxtiming = 10.f;
    // static bool isinitialized = false;
    // if (isinitialized == false) {
    //     gridUpdateEntities(world.archetype_dynamic, gridcellsize);
    //     isinitialized = true;
    // }
    // log("grid timer = %f", gridtimer);
    // if (gridtimer == 0.f) {
    //     gridUpdateEntities(world.archetype_dynamic, gridcellsize);
    // }

    logTimingStart();
    gridUpdateEntities(world.archetype_dynamic, gridcellsize);
    MapIterator_Array_i32 griditerator = MapIterator_Array_i32_create(grid);
    while (MapIterator_Array_i32_next(&griditerator)) {
        for (i32 pass = 0; pass < max_pass_count; ++pass) {
            for (i32 i = 0; i < griditerator.val.length; ++i) {
                for (i32 j = 0; j < griditerator.val.length; ++j) {
                    // printf("iter'd hash result = %llu\n", griditerator.val.length);
                    collideCirclesSystem(&world.archetype_dynamic->game_component, i, &world.archetype_dynamic->game_component, j);
                }
            }
        }
    }
    // log("grid length = %llu", grid->length);
    gridUpdateEntitiesDestroy();
    logTimingEnd(game_log, "grid partition collisions");

    // if (gridtimer >= maxtiming) {
    //     gridUpdateEntitiesDestroy();
    //     gridtimer = 0.f;
    // }
    // if (gridtimer < maxtiming) {
    //     gridtimer += game_clocks.deltatime;
    // }
#endif

    // $camera
    //---------------------------------------------------------------------------------------------------
    proj = glms_perspective(glm_rad(20.f), cast(f32, game_viewport.width) / cast(f32, game_viewport.height), 0.1f, 100.f);
    // proj = glms_ortho(0.f, cast(f32, game_viewport.width), 0.f, cast(f32, game_viewport.height), 0.1f, 100.f);
    view = glms_mat4_identity();
    mat4s camera_model = glms_mat4_identity();
    view = glms_translate(view, (vec3s){0.f, 0.f, -25.f});
    view = glms_rotate(view, glm_rad(45.f), (vec3s){1.f, 0.f, 0.f});
    view = glms_rotate(view, glm_rad(-45.f), (vec3s){0.f, 1.f, 0.f});
    view = glms_rotate(view, glm_rad(0.f), (vec3s){0.f, 0.f, 1.f});
    vec4s invpos = glms_vec4_scale(world.archetype_dynamic->game_component.positions.data[EntityHero], -1.f);
    camera_model = glms_translate(camera_model, (vec3s){invpos.x, invpos.y, invpos.z});
    view = glms_mat4_mul(view, camera_model);
    glms_frustum_planes(glms_mat4_mul(proj, view), frustum_planes);
    mat4s inv_view = glms_mat4_inv(view);
    cam_pos = (vec4s){inv_view.col[3].x, inv_view.col[3].y, inv_view.col[3].z};

    // $gui
    //---------------------------------------------------------------------------------------------------
    guiview = glms_mat4_identity();
    guiproj = glms_ortho(0.f, cast(f32, game_viewport.width), 0.f, cast(f32, game_viewport.height), 0.1f, 100.f);
    guiview = glms_translate(guiview, (vec3s){cast(f32, game_viewport.width) * .5f, cast(f32, game_viewport.height) * .5f, -.1f});
    for (i32 i = 0; i < 1; ++i) {
        // vec4s enemypos = world.archetype_dynamic->game_component.positions.data[1];
        //---------------------------------------------------------------------------------------------------
        guimodel = glms_mat4_identity();
        // guimodel = glms_translate(guimodel, (vec4s){-.8f, -.8f, 0.f});
        guimodel = glms_translate(guimodel, (vec3s){0.f, 0.f, 0.f});
        guimodel = glms_rotate_x(guimodel, 0.f);
        guimodel = glms_rotate_y(guimodel, 0.f);
        guimodel = glms_rotate_z(guimodel, 0.f);
        guimodel = glms_scale(guimodel, (vec3s){10.f, 10.f, 10.f});
        // f32 hpscale = (world.archetype_dynamic->attribstate.health.data[EntityHero] / 1000.f) * .1f;
        // guimodel = glms_scale(guimodel, (vec4s){hpscale, .05f, 1.f});
        // guimodel = glms_scale(guimodel, (vec4s){game_viewport.width * .5f, 10.f, 10.f});
    }

    // $mouse deprojection
    //---------------------------------------------------------------------------------------------------
    // printf("rot = %f\n", rot);
    // game_component->models.data[EntityHero] = glms_translate(game_component->models.data[EntityHero], (vec4s){((f32)input->MousePos.x / (1024.f / 4.f)) - 2.f, (((f32)input->MousePos.y / (576.f / 4.f)) * -1.f) + 2.f, 0.f});
    // game_component->models.data[EntityHero] = glms_translate(game_component->models.data[EntityHero], game_component->positions.data[EntityHero]);
    // game_component->models.data[EntityHero] = glms_rotate(game_component->models.data[EntityHero], glm_rad(rot), (vec4s){1.f, 0.f, 1.f});
    static_local bool s = true;
    // printf("%d\n", input->MouseButtons[0].ended_down);
    if (input->MouseButtons[0].ended_down) { s = false; } else { s = true; }
    // glUniform1f(glGetUniformLocation(game_component->shaders.data[EntityHero], "scl"), s);
    // // glUniform3f(glGetUniformLocation(game_component->shaders.data[EntityHero], "inputPos"), input->MousePos.x, 0.f, 0.f);
    // // glUniform3f(glGetUniformLocation(game_component->shaders.data[EntityHero], "inputPos"), 0.f, 0.f, 0.f);

    // $models
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_mat4_identity();
        vec4s position = world.archetype_dynamic->game_component.positions.data[i];
        world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_translate(world.archetype_dynamic->gfx_skin_component.models.data[i], (vec3s){position.x, position.y, position.z});
        world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_x(world.archetype_dynamic->gfx_skin_component.models.data[i], world.archetype_dynamic->game_component.rotations.data[i].x);
        world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_y(world.archetype_dynamic->gfx_skin_component.models.data[i], world.archetype_dynamic->game_component.rotations.data[i].y);
        world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_z(world.archetype_dynamic->gfx_skin_component.models.data[i], world.archetype_dynamic->game_component.rotations.data[i].z);
        // world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_scale(world.archetype_dynamic->gfx_skin_component.models.data[i], world.archetype_dynamic->game_component.scales.data[i]);
        world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_scale(world.archetype_dynamic->gfx_skin_component.models.data[i], (vec3s){.01f, .01f, .01f});
    }
    for (i32 i = 0; i < world.archetype_guibars->entity_data.entity_length; ++i) {
        vec4s position = world.archetype_dynamic->game_component.positions.data[i];
        position.y += 2.f;
        const f32 gui_scale_x = 0.45f;
        const f32 gui_scale_y = 0.025f;
        world.archetype_guibars->guibarsstate.models.data[i] = glms_mat4_identity();
        world.archetype_guibars->guibarsstate.models.data[i] = glms_translate(world.archetype_guibars->guibarsstate.models.data[i], (vec3s){position.x, position.y, position.z});
        world.archetype_guibars->guibarsstate.models.data[i] = glms_rotate_z(world.archetype_guibars->guibarsstate.models.data[i], glm_rad(0.f));
        world.archetype_guibars->guibarsstate.models.data[i] = glms_rotate_y(world.archetype_guibars->guibarsstate.models.data[i], glm_rad(45.f));
        world.archetype_guibars->guibarsstate.models.data[i] = glms_rotate_x(world.archetype_guibars->guibarsstate.models.data[i], glm_rad(-45.f));
        world.archetype_guibars->guibarsstate.models.data[i] = glms_scale(world.archetype_guibars->guibarsstate.models.data[i], (vec3s){gui_scale_x, gui_scale_y, 1.f});
    }
    for (i32 i = 0; i < world.archetype_guibuttons->entity_data.entity_length; ++i) {
        // vec4s position = world.archetype_dynamic->game_component.positions.data[i];
        // vec4s position = (vec4s){0.f};
        vec4s position = world.archetype_dynamic->game_component.positions.data[0];
        const f32 gui_scale_x = 0.5f;
        const f32 gui_scale_y = 0.5f;
        world.archetype_guibuttons->gui_buttons_state.models.data[i] = glms_mat4_identity();
        world.archetype_guibuttons->gui_buttons_state.models.data[i] = glms_translate(world.archetype_guibuttons->gui_buttons_state.models.data[i], (vec3s){position.x, position.y, position.z});
        world.archetype_guibuttons->gui_buttons_state.models.data[i] = glms_rotate_z(world.archetype_guibuttons->gui_buttons_state.models.data[i], glm_rad(0.f));
        world.archetype_guibuttons->gui_buttons_state.models.data[i] = glms_rotate_y(world.archetype_guibuttons->gui_buttons_state.models.data[i], glm_rad(45.f));
        world.archetype_guibuttons->gui_buttons_state.models.data[i] = glms_rotate_x(world.archetype_guibuttons->gui_buttons_state.models.data[i], glm_rad(-45.f));
        world.archetype_guibuttons->gui_buttons_state.models.data[i] = glms_scale(world.archetype_guibuttons->gui_buttons_state.models.data[i], (vec3s){gui_scale_x, gui_scale_y, 1.f});
    }
    for (i32 i = 0; i < world.archetype_guibuttons->entity_data.entity_length; ++i) {
        f32 movement = -10.f;
        f32 increment = (f32)i * 3.f;
        world.archetype_guibuttons->gui_buttons_state.models.data[i] = glms_translate(world.archetype_guibuttons->gui_buttons_state.models.data[i], (vec3s){movement + increment, -7.f, 0.f});
    }
    // world.archetype_guibuttons->gui_buttons_state.models.data[ButtonTrait] = glms_translate(world.archetype_guibuttons->gui_buttons_state.models.data[ButtonTrait], (vec4s){-6.5f, -8.f, 0.f});
    // world.archetype_guibuttons->gui_buttons_state.models.data[ButtonAttack] = glms_translate(world.archetype_guibuttons->gui_buttons_state.models.data[ButtonAttack], (vec4s){-4.0f, -8.f, 0.f});
    // world.archetype_guibuttons->gui_buttons_state.models.data[ButtonPower] = glms_translate(world.archetype_guibuttons->gui_buttons_state.models.data[ButtonPower], (vec4s){-1.5f, -8.f, 0.f});
    // world.archetype_guibuttons->gui_buttons_state.models.data[ButtonSpecial] = glms_translate(world.archetype_guibuttons->gui_buttons_state.models.data[ButtonSpecial], (vec4s){1.5f, -8.f, 0.f});
    // world.archetype_guibuttons->gui_buttons_state.models.data[ButtonDefense] = glms_translate(world.archetype_guibuttons->gui_buttons_state.models.data[ButtonDefense], (vec4s){4.f, -8.f, 0.f});
    // world.archetype_guibuttons->gui_buttons_state.models.data[ButtonUltimate] = glms_translate(world.archetype_guibuttons->gui_buttons_state.models.data[ButtonUltimate], (vec4s){6.5f, -8.f, 0.f});
    // world.archetype_guibuttons->gui_buttons_state.models.data[ButtonDash] = glms_translate(world.archetype_guibuttons->gui_buttons_state.models.data[ButtonDash], (vec4s){-8.5f, -8.f, 0.f});
    // world.archetype_guibuttons->gui_buttons_state.models.data[ButtonInteract] = glms_translate(world.archetype_guibuttons->gui_buttons_state.models.data[ButtonInteract], (vec4s){-10.5f, -8.f, 0.f});
    for (i32 i = 0; i < world.archetype_sprite->entity_data.entity_length; ++i) {
        vec4s position = world.archetype_dynamic->game_component.positions.data[0];
        world.archetype_sprite->models.data[i] = glms_mat4_identity();
        world.archetype_sprite->models.data[i] = glms_translate(world.archetype_sprite->models.data[i], (vec3s){position.x, position.y, position.z});
        world.archetype_sprite->models.data[i] = glms_rotate_z(world.archetype_sprite->models.data[i], glm_rad(0.f));
        world.archetype_sprite->models.data[i] = glms_rotate_y(world.archetype_sprite->models.data[i], glm_rad(0.f));
        world.archetype_sprite->models.data[i] = glms_rotate_x(world.archetype_sprite->models.data[i], glm_rad(-90.f));
        f32 const sprite_scale = 3.f;
        world.archetype_sprite->models.data[i] = glms_scale(world.archetype_sprite->models.data[i], (vec3s){sprite_scale, sprite_scale, sprite_scale});
    }
    for (i32 i = 0; i < world.archetype_slash->entity_data.entity_border; ++i) {
        vec4s position = world.archetype_dynamic->game_component.positions.data[i];
        vec4s rot = world.archetype_dynamic->game_component.rotations.data[i];
        world.archetype_slash->models.data[i] = glms_mat4_identity();
        world.archetype_slash->models.data[i] = glms_translate(world.archetype_slash->models.data[i], (vec3s){position.x, position.y, position.z});
        // note(ibrahim): rotations are stored in radians
        world.archetype_slash->models.data[i] = glms_rotate_z(world.archetype_slash->models.data[i], rot.z);
        world.archetype_slash->models.data[i] = glms_rotate_y(world.archetype_slash->models.data[i], rot.y);
        world.archetype_slash->models.data[i] = glms_rotate_x(world.archetype_slash->models.data[i], rot.x);
        // log(game_log, "{%f, %f, %f}", rot.x, rot.y, rot.z);
        world.archetype_slash->models.data[i] = glms_scale(world.archetype_slash->models.data[i], (vec3s){1.f, 1.f, 1.f});
    }
#ifdef DEBUGRENDER
    for (i32 i = 0; i < 1; ++i) {
        tmodel = glms_mat4_identity();
        tmodel = glms_translate(tmodel, world.archetype_dynamic->game_component.positions.data[EntityHero]);
        tmodel = glms_rotate_x(tmodel, world.archetype_dynamic->game_component.rotations.data[EntityHero].x);
        tmodel = glms_rotate_y(tmodel, world.archetype_dynamic->game_component.rotations.data[EntityHero].y);
        tmodel = glms_rotate_z(tmodel, world.archetype_dynamic->game_component.rotations.data[EntityHero].z);
        tmodel = glms_scale(tmodel, (vec4s){1.f, 1.f, 1.f});
    }
    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        world.archetype_dynamic->dbgstate.models.data[i] = glms_mat4_identity();
        world.archetype_dynamic->dbgstate.models.data[i] = glms_translate(world.archetype_dynamic->dbgstate.models.data[i], world.archetype_dynamic->game_component.positions.data[i]);
        world.archetype_dynamic->dbgstate.models.data[i] = glms_rotate_x(world.archetype_dynamic->dbgstate.models.data[i], world.archetype_dynamic->game_component.rotations.data[i].x);
        world.archetype_dynamic->dbgstate.models.data[i] = glms_rotate_y(world.archetype_dynamic->dbgstate.models.data[i], world.archetype_dynamic->game_component.rotations.data[i].y);
        world.archetype_dynamic->dbgstate.models.data[i] = glms_rotate_z(world.archetype_dynamic->dbgstate.models.data[i], world.archetype_dynamic->game_component.rotations.data[i].z);
        world.archetype_dynamic->dbgstate.models.data[i] = glms_scale(world.archetype_dynamic->dbgstate.models.data[i], world.archetype_dynamic->game_component.scales.data[i]);
    }
#endif
    // for (i32 i = 0; i < 1; ++i) {
    //     world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_mat4_identity();
    //     world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_translate(world.archetype_dynamic->gfx_skin_component.models.data[i], world.archetype_dynamic->game_component.positions.data[i]);
    //     world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_x(world.archetype_dynamic->gfx_skin_component.models.data[i], world.archetype_dynamic->game_component.rotations.data[i].x);
    //     world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_y(world.archetype_dynamic->gfx_skin_component.models.data[i], world.archetype_dynamic->game_component.rotations.data[i].y);
    //     world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_z(world.archetype_dynamic->gfx_skin_component.models.data[i], world.archetype_dynamic->game_component.rotations.data[i].z);
    //     world.archetype_dynamic->gfx_skin_component.models.data[i] = glms_scale(world.archetype_dynamic->gfx_skin_component.models.data[i], world.archetype_dynamic->game_component.scales.data[i]);
    //     world.archetype_dynamic->dbgstate.models.data[i] = world.archetype_dynamic->gfx_skin_component.models.data[i];
    // }
    for (i32 i = 0; i < world.archetype_static->entity_data.entity_length; ++i) {
        vec4s position = world.archetype_static->game_component.positions.data[i];
        vec4s scales = world.archetype_static->game_component.scales.data[i];
        world.archetype_static->gfx_component.models.data[i] = glms_mat4_identity();
        world.archetype_static->gfx_component.models.data[i] = glms_translate(world.archetype_static->gfx_component.models.data[i], (vec3s){position.x, position.y, position.z});
        world.archetype_static->gfx_component.models.data[i] = glms_rotate_x(world.archetype_static->gfx_component.models.data[i], world.archetype_static->game_component.rotations.data[i].x);
        world.archetype_static->gfx_component.models.data[i] = glms_rotate_y(world.archetype_static->gfx_component.models.data[i], world.archetype_static->game_component.rotations.data[i].y);
        world.archetype_static->gfx_component.models.data[i] = glms_rotate_z(world.archetype_static->gfx_component.models.data[i], world.archetype_static->game_component.rotations.data[i].z);
        world.archetype_static->gfx_component.models.data[i] = glms_scale(world.archetype_static->gfx_component.models.data[i], (vec3s){scales.x, scales.y, scales.z});
        world.archetype_static->dbgstate.models.data[i] = world.archetype_static->gfx_component.models.data[i];
        // world.archetype_static->gfx_component.models.data[i] = world.archetype_static->game_component.models.data[i];
    }
    for (i32 i = 0; i < world.archetype_ground->entity_data.entity_length; ++i) {
        world.archetype_ground->gfx_component.models.data[i] = glms_mat4_identity();
        vec4s position = world.archetype_ground->gfx_component.positions.data[i];
        world.archetype_ground->gfx_component.models.data[i] = glms_translate(world.archetype_ground->gfx_component.models.data[i], (vec3s){position.x, position.y, position.z});
        // world.archetype_ground->gfx_component.models.data[i] = glms_rotate_x(world.archetype_ground->gfx_component.models.data[i], world.archetype_ground->gfx_component.rotations.data[i].x);
        // world.archetype_ground->gfx_component.models.data[i] = glms_rotate_y(world.archetype_ground->gfx_component.models.data[i], world.archetype_ground->gfx_component.rotations.data[i].y);
        // world.archetype_ground->gfx_component.models.data[i] = glms_rotate_z(world.archetype_ground->gfx_component.models.data[i], world.archetype_ground->gfx_component.rotations.data[i].z);
        // world.archetype_ground->gfx_component.models.data[i] = glms_scale(world.archetype_ground->gfx_component.models.data[i], world.archetype_ground->gfx_component.scales.data[i]);
        // world.archetype_ground->dbgstate.models.data[i] = world.archetype_ground->gfx_component.models.data[i];
        // world.archetype_ground->gfx_component.models.data[i] = world.archetype_ground->gfx_component.models.data[i];
    }
    for (i32 i = 0; i < world.archetype_landscape->entity_data.entity_length; ++i) {
        world.archetype_landscape->gfx_landscape_component.models.data[i] = glms_mat4_identity();
        vec4s position = world.archetype_landscape->gfx_landscape_component.positions.data[i];
        world.archetype_landscape->gfx_landscape_component.models.data[i] = glms_translate(world.archetype_landscape->gfx_landscape_component.models.data[i], (vec3s){position.x, position.y, position.z});
        // world.archetype_landscape->gfx_landscape_component.models.data[i] = glms_rotate_x(world.archetype_landscape->gfx_landscape_component.models.data[i], world.archetype_landscape->gfx_landscape_component.rotations.data[i].x);
        // world.archetype_landscape->gfx_landscape_component.models.data[i] = glms_rotate_y(world.archetype_landscape->gfx_landscape_component.models.data[i], world.archetype_landscape->gfx_landscape_component.rotations.data[i].y);
        // world.archetype_landscape->gfx_landscape_component.models.data[i] = glms_rotate_z(world.archetype_landscape->gfx_landscape_component.models.data[i], world.archetype_landscape->gfx_landscape_component.rotations.data[i].z);
        // world.archetype_landscape->gfx_landscape_component.models.data[i] = glms_scale(world.archetype_landscape->gfx_landscape_component.models.data[i], world.archetype_landscape->gfx_landscape_component.scales.data[i]);
        // world.archetype_landscape->dbgstate.models.data[i] = world.archetype_landscape->gfx_landscape_component.models.data[i];
        // world.archetype_landscape->gfx_landscape_component.models.data[i] = world.archetype_landscape->gfx_landscape_component.models.data[i];
    }
    // note(ibrahim): fix later!
    // for (i32 i = 0; i < world.archetype_light->entity_data.entity_length; ++i) {
    //     world.archetype_light->gfx_component.models.data[i] = glms_mat4_identity();
    //     vec4s position = world.archetype_static->game_component.positions.data[i];
    //     vec4s scales = world.archetype_static->game_component.scales.data[i];
    //     // log("light archetype position = %f, %f, %f", world.archetype_light->gfx_component.positions.data[i].x, world.archetype_light->gfx_component.positions.data[i].y, world.archetype_light->gfx_component.positions.data[i].z);
    //     world.archetype_light->gfx_component.models.data[i] = glms_translate(world.archetype_light->gfx_component.models.data[i], (vec3s){position.x, position.y, position.z});
    //     world.archetype_light->gfx_component.models.data[i] = glms_rotate_x(world.archetype_light->gfx_component.models.data[i], world.archetype_light->gfx_component.rotations.data[i].x);
    //     world.archetype_light->gfx_component.models.data[i] = glms_rotate_x(world.archetype_light->gfx_component.models.data[i], world.archetype_light->gfx_component.rotations.data[i].y);
    //     world.archetype_light->gfx_component.models.data[i] = glms_rotate_x(world.archetype_light->gfx_component.models.data[i], world.archetype_light->gfx_component.rotations.data[i].z);
    //     world.archetype_light->gfx_component.models.data[i] = glms_scale(world.archetype_light->gfx_component.models.data[i], (vec3s){scales.x, scales.y, scales.z});
    // }

}

void njin_render(njin_memory *memory, njin_clocks game_clocks, njin_viewport game_viewport) {
    //--------------------------------------------------------------------------------------------------- 
    // $render
    //--------------------------------------------------------------------------------------------------- 
    glClearColor(backgroundcolor.x, backgroundcolor.y, backgroundcolor.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
#ifdef MRT
    glBindFramebuffer(GL_FRAMEBUFFER, game_framebuffer_payload->fbo);
#else
    // glBindFramebuffer(GL_FRAMEBUFFER, 0);
#endif
    glViewport(0, 0, game_viewport.width, game_viewport.height);
    glEnable(GL_DEPTH_TEST);
    // glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    // glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    GLenum bufs[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
    // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); // wireframe
    // glDrawBuffers(2, bufs);

    // ropsCheckError_();
    {
    memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
        Array_i32 frustum_cull_indices;
        frustum_cull_indices = Array_i32_reserve(&memory->transient, 1024);

        for (i32 i = 0; i < world.archetype_ground->entity_data.entity_length; ++i) {
            if(frustum_sphere_test(world.archetype_ground->gfx_component.positions.data[i], world.archetype_ground->gfx_component.bounding_radii.data[i], frustum_planes)) {
                Array_i32_append(&memory->transient, &frustum_cull_indices, i);
            }
        }
        // log(game_log, "frustum_cull_indices.length = %llu", frustum_cull_indices.length);
        // for (i32 i = 0; i < world.archetype_ground->entity_data.entity_length; ++i) {
        for (i32 i = 0; i < frustum_cull_indices.length; ++i) {
            i32 index = frustum_cull_indices.data[i];
            glUseProgram(world.archetype_ground->gfx_component.shaders.data[index].id);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, world.archetype_ground->gfx_component.textures.data[index]);
            glActiveTexture(GL_TEXTURE1);
            // glBindTexture(GL_TEXTURE_2D, njin_res_tex_array[resource_tex_checkerfloor]);
            glBindTexture(GL_TEXTURE_2D, world.archetype_ground->gfx_component.textures.data[index]);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &world.archetype_ground->gfx_component.shaders.data[index], "material.ambient"), 0.7f, 0.9f, 1.0f);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &world.archetype_ground->gfx_component.shaders.data[index], "material.diffuse"), 1.0f, 1.0f, 1.0f);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &world.archetype_ground->gfx_component.shaders.data[index], "material.specular"), 1.0f, 1.0f, 1.0f);
            glUniform1f(shops_shader_uniform_get(&memory->permanent, &world.archetype_ground->gfx_component.shaders.data[index], "material.shininess"), 32.0f);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &world.archetype_ground->gfx_component.shaders.data[index], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
            shops_uniform_mvp_bind(ubo_mvp, world.archetype_ground->gfx_component.models.data[index], view, proj);
            glBindVertexArray(world.archetype_ground->gfx_component.vaos.data[index]);
            glDrawElements(GL_TRIANGLES, world.archetype_ground->gfx_component.idxcounts.data[index], GL_UNSIGNED_INT, 0);
        }
        Array_i32_destroy(arena_temp.arena, &frustum_cull_indices);
    memops_arena_temp_end(arena_temp);
    }

    for (i32 i = 0; i < world.archetype_landscape->entity_data.entity_length; ++i) {
        glUseProgram(world.archetype_landscape->gfx_landscape_component.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, world.archetype_landscape->gfx_landscape_component.textures_0.data[i]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, world.archetype_landscape->gfx_landscape_component.textures_1.data[i]);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, world.archetype_landscape->gfx_landscape_component.textures_2.data[i]);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, world.archetype_landscape->gfx_landscape_component.textures_mask.data[i]);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, njin_res_tex_array[resource_tex_white]);
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, njin_res_tex_array[resource_tex_white]);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &world.archetype_landscape->gfx_landscape_component.shaders.data[i], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &world.archetype_landscape->gfx_landscape_component.shaders.data[i], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &world.archetype_landscape->gfx_landscape_component.shaders.data[i], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &world.archetype_landscape->gfx_landscape_component.shaders.data[i], "material.shininess"), 32.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &world.archetype_landscape->gfx_landscape_component.shaders.data[i], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
        shops_uniform_mvp_bind(ubo_mvp, world.archetype_landscape->gfx_landscape_component.models.data[i], view, proj);
        // glUniformMatrix4fv(shops_shader_uniform_get(&memory->permanent, &world.archetype_landscape->gfx_landscape_component.shaders.data[i], "uTiling0"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(world.archetype_landscape->gfx_landscape_component.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, world.archetype_landscape->gfx_landscape_component.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    // printf("LANDSCAPE ENTITY COUNT: %d\n", world.archetype_landscape->entity_data.entity_length);
    // for (i32 i = 0; i < world.archetype_landscape->entity_data.entity_length; ++i) {
    //     printf("L%d: vao=%u idx=%u tex0=%u tex1=%u tex2=%u mask=%u\n",
    //         i,
    //         world.archetype_landscape->gfx_component.vaos.data[i],
    //         world.archetype_landscape->gfx_component.idxcounts.data[i],
    //         world.archetype_landscape->gfx_component.textures_0.data[i],
    //         world.archetype_landscape->gfx_component.textures_1.data[i],
    //         world.archetype_landscape->gfx_component.textures_2.data[i],
    //         world.archetype_landscape->gfx_component.textures_mask.data[i]
    //     );
    // }

    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        Array_mat4s transforms = world.archetype_dynamic->actionstate.animators.data[i].final_bone_matrices;
        glUseProgram(world.archetype_dynamic->gfx_skin_component.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, world.archetype_dynamic->gfx_skin_component.textures.data[i]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, world.archetype_dynamic->gfx_skin_component.textures.data[i]);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "material.shininess"), 32.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
        static f32 star_shader_time_variable = 0.f;
        star_shader_time_variable += game_clocks.deltatime * .01f;
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "time"), star_shader_time_variable);
        i32 bone_length = transforms.length;
        if (bone_length > 100) { bone_length = 100; }
        glBindBuffer(GL_UNIFORM_BUFFER, ubo_bones);
        glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(mat4s) * bone_length, transforms.data);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);
        // for (i32 k = 0; k < transforms.length - 1; k++) {
        //     glUniformMatrix4fv(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], (char *)bone_uniforms.data[k].data), 1, GL_FALSE, &transforms.data[k].m00);
        // }
        shops_uniform_mvp_bind(ubo_mvp, world.archetype_dynamic->gfx_skin_component.models.data[i], view, proj);
        glBindVertexArray(world.archetype_dynamic->gfx_skin_component.modelskins.data[i].meshes.data[0].vao);
        glDrawElements(GL_TRIANGLES, world.archetype_dynamic->gfx_skin_component.modelskins.data[i].meshes.data[0].indices.length, GL_UNSIGNED_INT, 0);
    }

    {
    memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
        Array_i32 frustum_cull_indices;
        frustum_cull_indices = Array_i32_reserve(&memory->transient, 1024);
        for (i32 i = 0; i < world.archetype_static->entity_data.entity_length; ++i) {
            if(frustum_sphere_test(world.archetype_static->game_component.positions.data[i], world.archetype_static->gfx_component.bounding_radii.data[i], frustum_planes)) {
                Array_i32_append(&memory->transient, &frustum_cull_indices, i);
            }
        }
        // log(game_log, "frustum_cull_indices.length = %llu", frustum_cull_indices.length);
        // for (i32 i = 0; i < world.archetype_static->entity_data.entity_length; ++i) {
        for (i32 i = 0; i < frustum_cull_indices.length; ++i) {
            i32 index = frustum_cull_indices.data[i];
            glUseProgram(world.archetype_static->gfx_component.shaders.data[index].id);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, world.archetype_static->gfx_component.textures.data[index]);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, world.archetype_static->gfx_component.textures.data[index]);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &world.archetype_static->gfx_component.shaders.data[index], "material.ambient"), 0.7f, 0.9f, 1.0f);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &world.archetype_static->gfx_component.shaders.data[index], "material.diffuse"), 1.0f, 1.0f, 1.0f);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &world.archetype_static->gfx_component.shaders.data[index], "material.specular"), 1.0f, 1.0f, 1.0f);
            glUniform1f(shops_shader_uniform_get(&memory->permanent, &world.archetype_static->gfx_component.shaders.data[index], "material.shininess"), 32.0f);
            shops_uniform_mvp_bind(ubo_mvp, world.archetype_static->gfx_component.models.data[index], view, proj);
            glBindVertexArray(world.archetype_static->gfx_component.vaos.data[index]);
            //// // GLDEBUG
            //// // ---
            //// int ebo_size = 0;
            //// glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &ebo_size);
            //// printf("EBO size = %d\n", ebo_size);
            //// // ---
            //// int stride = 0;
            //// glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &stride);
            //// printf("stride = %d\n", stride);
            //// // ---
            //// for (int a = 0; a < 3; ++a) {
            ////     int enabled = 0;
            ////     glGetVertexAttribiv(a, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &enabled);
            ////     printf("attrib %d enabled = %d\n", a, enabled);
            //// }
            //// // ---
            //// int type0 = 0;
            //// glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_TYPE, &type0);
            //// printf("type0 = %d (GL_FLOAT=%d)\n", type0, GL_FLOAT);
            //// // ---
            //// int ebo = 0;
            //// glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &ebo);
            //// printf("EBO binding = %d\n", ebo);
            //// // ---
            glDrawElements(GL_TRIANGLES, world.archetype_static->gfx_component.idxcounts.data[index], GL_UNSIGNED_INT, 0);
        }
        Array_i32_destroy(arena_temp.arena, &frustum_cull_indices);
    memops_arena_temp_end(arena_temp);
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    for (i32 i = 0; i < world.archetype_slash->entity_data.entity_border; ++i) {
        // if (world.archetype_slash->is_active.data[i]) {
            glUseProgram(world.archetype_slash->shaders.data[i].id);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, world.archetype_slash->textures.data[i]);
            // log(game_log, "ranges{%f, %f}", world.archetype_slash->frame_ranges.data[i].x, world.archetype_slash->frame_ranges.data[i].y);
            if (i == EntityHero) {
                glUniform4f(shops_shader_uniform_get(&memory->permanent, &world.archetype_slash->shaders.data[i], "uColor"), 0.0f, 0.4f, 0.8f, 1.0f);
            } else {
                glUniform4f(shops_shader_uniform_get(&memory->permanent, &world.archetype_slash->shaders.data[i], "uColor"), 0.8f, 0.0f, 0.0f, 0.2f);
            }
            glUniform1f(shops_shader_uniform_get(&memory->permanent, &world.archetype_slash->shaders.data[i], "uStartTime"), world.archetype_slash->frame_ranges.data[i].x * game_clocks.fixedtimestep);
            glUniform1f(shops_shader_uniform_get(&memory->permanent, &world.archetype_slash->shaders.data[i], "uEndTime"), world.archetype_slash->frame_ranges.data[i].y * game_clocks.fixedtimestep);
            glUniform1f(shops_shader_uniform_get(&memory->permanent, &world.archetype_slash->shaders.data[i], "uTime"), world.archetype_slash->frame_elapsed_times.data[i]);
            // log(game_log, "time elapsed: %f", (f32)game_clocks.timeelapsed);
            world.archetype_slash->frame_elapsed_times.data[i] += game_clocks.fixedtimestep;
            // world.archetype_slash->frame_indices.data[i] += 1;
            shops_uniform_mvp_bind(ubo_mvp, world.archetype_slash->models.data[i], view, proj);
            glBindVertexArray(world.archetype_slash->vaos.data[i]);
            glDrawElements(GL_TRIANGLES, world.archetype_slash->idxcounts.data[i], GL_UNSIGNED_INT, 0);
        // }
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glBindVertexArray(0);

    // for (i32 i = 0; i < world.archetype_light->entity_data.entity_length; ++i) {
    //     glUseProgram(world.archetype_light->gfx_component.shaders.data[i].id);
    //     glActiveTexture(GL_TEXTURE0);
    //     glBindTexture(GL_TEXTURE_2D, world.archetype_light->gfx_component.textures.data[i]);
    //     glUniform4f(shops_shader_uniform_get(&memory->permanent, &world.archetype_light->gfx_component.shaders.data[i], "Color"), 1.0f, 1.0f, 1.0f, 1.0f);
    //     glUniformMatrix4fv(shops_shader_uniform_get(&memory->permanent, &world.archetype_light->gfx_component.shaders.data[i], "model"), 1, GL_FALSE, &world.archetype_light->gfx_component.models.data[i].m00);
    //     glUniformMatrix4fv(shops_shader_uniform_get(&memory->permanent, &world.archetype_light->gfx_component.shaders.data[i], "view"), 1, GL_FALSE, &view.m00);
    //     glUniformMatrix4fv(shops_shader_uniform_get(&memory->permanent, &world.archetype_light->gfx_component.shaders.data[i], "proj"), 1, GL_FALSE, &proj.m00);
    //     glBindVertexArray(world.archetype_light->gfx_component.vaos.data[i]);
    //     glDrawElements(GL_TRIANGLES, world.archetype_light->gfx_component.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    // }

#ifdef DEBUGRENDER
    glDisable(GL_DEPTH_TEST);
    for (i32 i = 0; i < world.archetype_dynamic->entity_data.entity_length; ++i) {
        glUseProgram(world.archetype_dynamic->dbgstate.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, world.archetype_dynamic->dbgstate.textures.data[i]);
        glUniform4f(shops_shader_uniform_get(&memory->permanent, &world.archetype_dynamic->dbgstate.shaders.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        // glUniform4f(shops_shader_uniform_get(&memory->permanent, &world.archetype_dynamic->dbgstate.shaders.data[i], "ColorNonExistent"), 0.0f, 1.0f, 0.0f, 1.0f);
        // ropsCheckError_();
        uniform_mvp_bind(ubo_mvp, world.archetype_dynamic->dbgstate.models.data[i], view, proj);
        glBindVertexArray(world.archetype_dynamic->dbgstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, world.archetype_dynamic->dbgstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < world.archetype_static->entity_data.entity_length; ++i) {
        glUseProgram(world.archetype_static->dbgstate.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, world.archetype_static->dbgstate.textures.data[i]);
        glUniform4f(shops_shader_uniform_get(&memory->permanent, &world.archetype_static->dbgstate.shaders.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        uniform_mvp_bind(ubo_mvp, world.archetype_static->dbgstate.models.data[i], view, proj);
        glBindVertexArray(world.archetype_static->dbgstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, world.archetype_static->dbgstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < 3; ++i) {
        glUseProgram(world.archetype_static->dbgstate.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, world.archetype_static->dbgstate.textures.data[i]);
        glUniform4f(shops_shader_uniform_get(&memory->permanent, &world.archetype_static->dbgstate.shaders.data[i], "Color"), 1.0f, 0.0f, 1.0f, 1.0f);
        uniform_mvp_bind(ubo_mvp, tptsmodl[i], view, proj);
        glBindVertexArray(njin_res_mesh_array[resource_mesh_box].vao);
        glDrawElements(GL_TRIANGLES, njin_res_mesh_array[resource_mesh_box].indices_count, GL_UNSIGNED_INT, 0);
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);  
    for (i32 i = 0; i < 1; ++i) {
        glUseProgram(njin_res_shader_array[resource_shader_unlit].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, njin_res_tex_array[resource_tex_white]);
        glUniform4f(shops_shader_uniform_get(&memory->permanent, &world.archetype_static->dbgstate.shaders.data[i], "Color"), 1.0f, 0.0f, 1.0f, 0.3f);
        uniform_mvp_bind(ubo_mvp, tmodel, view, proj);
        glBindVertexArray(njin_res_mesh_array[resource_mesh_triangle].vao);
        glDrawElements(GL_TRIANGLES, njin_res_mesh_array[resource_mesh_triangle].indices_count, GL_UNSIGNED_INT, 0);
    }
    glDisable(GL_BLEND);
#endif

#ifdef MRT
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(njin_res_shader_array[resource_shader_fs_triangle].id);

    // Bind textures
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, game_framebuffer_payload->color_tex);
    glUniform1i(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uColor"), 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, game_framebuffer_payload->normal_tex);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glUniform1i(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uNormal"), 1);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, game_framebuffer_payload->depth_tex);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
    glUniform1i(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uDepth"), 2);

    // Common uniforms
    glUniform2f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uInvTexSize"), 1.f/(float)game_viewport.height, 1.f/(float)game_viewport.width);

    glUniform1f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uNear"), .1f);
    glUniform1f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uFar"),  100.f);

    // Edge tuning (reasonable defaults)
    glUniform1i(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uDebug"), 0);
    glUniform1f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uStrength"), 1.0f);
    glUniform1f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uKernelScale"), 0.5f);
    glUniform1f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uThresholdLo"), 0.035f);
    glUniform1f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uThresholdHi"), 0.05f);
    glUniform1f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uNormalDotEps"), .05f);
    glUniform1f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uDepthEps"), .002f);
    glUniform1f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uLumaWeight"), 0.05f);
    glUniform1f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uNormalWeight"), 1.0f);
    glUniform1f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uDepthWeight"), 1.3f);
    glUniform3f(glGetUniformLocation(njin_res_shader_array[resource_shader_fs_triangle].id, "uOutlineColor"), 0.0f, 0.0f, 0.0f);

    glBindVertexArray(game_framebuffer_payload->fsVAO);
    glDrawArrays(GL_TRIANGLES, 0, 3);
#endif

    glDisable(GL_DEPTH_TEST);
    for (i32 entity_index = 0; entity_index < world.archetype_guibars->entity_data.entity_length; ++entity_index) {
        glUseProgram(njin_res_shader_array[resource_shader_gui].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, njin_res_tex_array[resource_tex_white]);
        if (entity_index == 0) {
            glUniform4f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_gui], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        } else {
            glUniform4f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_gui], "Color"), 1.0f, 0.0f, 0.0f, 1.0f);
        }
        f32 hpscale = world.archetype_dynamic->attribstate.health.data[entity_index] / world.archetype_dynamic->attribstate.maxhealth.data[entity_index];
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_gui], "normalized_health"), hpscale);
        shops_uniform_mvp_bind(ubo_mvp, world.archetype_guibars->guibarsstate.models.data[entity_index], view, proj);
        glBindVertexArray(njin_res_mesh_array[resource_mesh_sprite].vao);
        glDrawElements(GL_TRIANGLES, njin_res_mesh_array[resource_mesh_sprite].indices_count, GL_UNSIGNED_INT, 0);
    }

    gops_archetype_gui_buttons_copy_data_to_gpu(world.archetype_dynamic, gpubuffer_buttons_state, ButtonCount);
    for (i32 i = 0; i < ButtonCount; ++i) {
        glUseProgram(njin_res_shader_array[resource_shader_action].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, world.archetype_guibuttons->gui_buttons_state.textures.data[i]);
        glUniform4f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_action], "Color"), 1.0f, 1.0f, 1.0f, 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_action], "normalized_value"), gpubuffer_buttons_state[i] / gpubuffer_buttons_max_state[i]);
        shops_uniform_mvp_bind(ubo_mvp, world.archetype_guibuttons->gui_buttons_state.models.data[i], view, proj);
        glBindVertexArray(njin_res_mesh_array[resource_mesh_sprite].vao);
        // glDrawElements(GL_TRIANGLES, njin_res_mesh_array[resource_mesh_sprite].indices_count, GL_UNSIGNED_INT, 0);
    }
    glEnable(GL_DEPTH_TEST);

    #if 1
    guiops_begin(&ui_input);
    {
    memops_arena_temp gui_memory = memops_arena_temp_begin(&memory->transient);
        guiops_drawlist draw_list = {0};
        draw_list.vtx_cap = ui_gpu.max_vtx;
        draw_list.vtx = memops_arena_push_array(&memory->transient, guiops_vtx, draw_list.vtx_cap);
        draw_list.vtx_count = 0;

        u32 white = 0xffffffff;
        u32 green = guiops_pack_rgba8(0.f, 1.f, 0.f, 1.f);

        if (gameplay_data.is_paused) {
            i32 height_mid = game_viewport.height * .5f;
            i32 width_mid = game_viewport.width * .5f;
            i32 panel_width = 300;
            i32 panel_height = 600;
            u32 panel = guiops_pack_rgba8(0.08f, 0.08f, 0.08f, 0.65f);
            guiops_rect_filled(&draw_list, width_mid - (f32)panel_width * .5f, height_mid - (f32)panel_height * .5f, panel_width, panel_height, panel);

            u32 button_color = guiops_pack_rgba8(0.f, 0.f, 0.5f, 1.0f);
            // guiops_rect_filled(&draw_list, width_mid - (f32)200 * .5f, height_mid - (f32)panel_height * .5f + 30, 200, 40, button_color);
            // resume:
            if (guiops_button(&ui_input, &draw_list, guiops_id("button.00"), width_mid - (f32)200 * .5f, height_mid - (f32)panel_height * .5f + 30, 200, 40, button_color)) {
                gameplay_data.is_paused = false;
            }
            u32 button_color_ = guiops_pack_rgba8(1.f, 0.f, 0.f, 1.0f);
            guiops_button(&ui_input, &draw_list, guiops_id("button.01"), width_mid - (f32)200 * .5f, height_mid - (f32)panel_height * .5f + 100, 200, 40, button_color_);

            static i32 slider_value = 25;
            guiops_slider(&ui_input, &draw_list, guiops_id("slider.00"), 10, 10, 255, &slider_value);
        }

        guiops_text_mono(&draw_list, 40, 40, green, "njinn");
        guiops_text_mono(&draw_list, 40, 40 + guiops_font_cell_h, white, "guiops online");
        guiops_text_mono(&draw_list, 40, 40 + guiops_font_cell_h * 2, white, "1234567890");

        {
            u32 ability_names[] = {
                guiops_id("spell.trait"), 
                guiops_id("spell.attack"), 
                guiops_id("spell.power"), 
                guiops_id("spell.special"), 
                guiops_id("spell.defense"), 
                guiops_id("spell.ulti"), 
                guiops_id("spell.blink"), 
                guiops_id("spell.interact")
            };
            // gui horizontal box
            u32 ability_count = sizeofarray(ability_names);
            u32 icon_size = 100;
            f32 gap = 12.f;
            f32 pad = 16.f;
            f32 bar_w = pad*2 + (f32)ability_count*icon_size + (f32)(ability_count - 1)*gap;
            f32 bar_h = pad*2 + (f32)icon_size;
            f32 bar_x = game_viewport.width * 0.5f - bar_w * 0.5f;   // left of bar
            f32 bar_y = game_viewport.height * 0.5f + 300.0f;        // top of bar
            f32 x0 = bar_x + pad;
            f32 y0 = bar_y + pad;
            for (i32 i = 0; i < ability_count; i++) {
                f32 x = x0 + (f32)i * (icon_size + gap);
                f32 y = y0;
                guiops_icon(&draw_list, ability_names[i], x, y, icon_size, icon_size, white);
            }

            // cooldown gui overlays
            for (i32 i = 0; i < ability_count; i++) {
                f32 x = x0 + (f32)i * (icon_size + gap);
                f32 y = y0;

                guiops_icon(&draw_list, ability_names[i], x, y, icon_size, icon_size, white);

                f32 cooldown_total = gpubuffer_buttons_max_state[i];
                assert(cooldown_total > 0.0f);

                f32 cooldown_value = gpubuffer_buttons_state[i];
                f32 norm = cooldown_value / cooldown_total;

                if (norm < 0.0f) norm = 0.0f;
                if (norm > 1.0f) norm = 1.0f;

                if (norm > 0.001f) {
                    f32 cover_h = norm * (f32)icon_size;
                    u32 overlay = guiops_pack_rgba8(0.0f, 0.0f, 0.0f, 0.8f);
                    guiops_rect_filled(&draw_list, x, y + (f32)icon_size - cover_h, (f32)icon_size, cover_h, overlay);

                    u32 edge = guiops_pack_rgba8(1.0f, 1.0f, 1.0f, 0.6f);
                    guiops_rect_filled(&draw_list, x, y + (f32)icon_size - cover_h - 2.0f, (f32)icon_size, 2.0f, edge);
                }
            }
        }


        {
            f32 hp = world.archetype_dynamic->attribstate.health.data[EntityHero];
            f32 hpmax = world.archetype_dynamic->attribstate.maxhealth.data[EntityHero];
            assert(hpmax > 0.0f);

            f32 hpscale = hp / hpmax;
            if (hpscale < 0.0f) hpscale = 0.0f;
            if (hpscale > 1.0f) hpscale = 1.0f;

            f32 bar_w = 500.f;
            f32 bar_h = 20.f;
            f32 bar_x = game_viewport.width * 0.5f - bar_w * 0.5f;
            f32 bar_y = game_viewport.height * 0.5f + 410.f;

            u32 bg = guiops_pack_rgba8(0.05f, 0.05f, 0.05f, 1.f);
            u32 fg = guiops_pack_rgba8(0.0f, 1.f, 0.f, 1.f);
            // u32 edge = guiops_pack_rgba8(1.0f, 1.0f, 1.0f, 0.12f);

            guiops_rect_filled(&draw_list, bar_x, bar_y, bar_w, bar_h, bg);
            guiops_rect_filled(&draw_list, bar_x, bar_y, bar_w * hpscale, bar_h, fg);
            // guiops_rect_filled(&draw_list, bar_x, bar_y, bar_w, 2.0f, edge);
            // guiops_rect_filled(&draw_list, bar_x, bar_y + bar_h - 2.0f, bar_w, 2.0f, edge);
        }

        // mouse
        u32 mouse_size = 64;
        guiops_icon(&draw_list, guiops_id("spell.cursor"), ui_input.mouse_x, ui_input.mouse_y, mouse_size, mouse_size, white);

        guiops_draw(memory, &ui_gpu, draw_list.vtx, draw_list.vtx_count, game_viewport, njin_res_shader_array[resource_shader_imgui], njin_res_tex_array[resource_tex_gui_atlas]);
    memops_arena_temp_end(gui_memory);
    }
    guiops_end(&ui_input);
    #endif
}

void njin_frame(njin_memory *memory, njin_clocks game_clocks, njin_input *input, njin_viewport game_viewport, njin_log *game_log, njin_framebuffer *game_framebuffer_payload) {
    //---------------------------------------------------------------------------------------------------
    // $initialize
    //---------------------------------------------------------------------------------------------------
    gops_world_load_on_request(memory, &world, &gameplay_data);
    if (!memory->initialized) {
        memory->initialized = true;
        njin_resource_load(memory);
        gops_world_load(memory, &world, gameplay_data.level_id);
        gameplay_data.enemies_total = world.archetype_dynamic->entity_data.entity_length - 1; // remove hero
        guiops_uigpu_initialize(&ui_gpu, 4096 * 6);
#ifdef MRT
        njin_fbo_scene_create(&game_framebuffer_payload->fbo, &game_framebuffer_payload->color_tex, &game_framebuffer_payload->normal_tex, &game_framebuffer_payload->depth_tex, game_viewport.width, game_viewport.height);
        glGenVertexArrays(1, &game_framebuffer_payload->fsVAO);
#endif
        // $light_config
        glUseProgram(njin_res_shader_array[resource_shader_light].id);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[0].ambient"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[0].diffuse"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[0].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[0].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[0].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[0].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[1].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[1].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[1].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[1].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[1].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[1].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[2].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[2].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[2].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[2].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[2].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[3].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[3].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[3].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[3].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "pointlights[3].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "dirlight.direction"), light_sun_dir.x, light_sun_dir.y, light_sun_dir.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "dirlight.ambient"), light_sun_amb.x, light_sun_amb.y, light_sun_amb.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "dirlight.diffuse"), light_sun_dif.x, light_sun_dif.y, light_sun_dif.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_light], "dirlight.specular"), light_sun_spc.x, light_sun_spc.y, light_sun_spc.z);

        glUseProgram(njin_res_shader_array[resource_shader_skin].id);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[0].ambient"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[0].diffuse"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[0].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[0].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[0].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[0].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[1].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[1].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[1].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[1].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[1].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[1].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[2].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[2].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[2].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[2].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[2].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[3].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[3].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[3].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[3].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "pointlights[3].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "dirlight.direction"), light_sun_dir.x, light_sun_dir.y, light_sun_dir.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "dirlight.ambient"), light_sun_amb.x, light_sun_amb.y, light_sun_amb.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "dirlight.diffuse"), light_sun_dif.x, light_sun_dif.y, light_sun_dif.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_skin], "dirlight.specular"), light_sun_spc.x, light_sun_spc.y, light_sun_spc.z);

        glUseProgram(njin_res_shader_array[resource_shader_landscape].id);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[0].ambient"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[0].diffuse"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[0].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[0].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[0].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[0].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[1].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[1].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[1].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[1].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[1].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[1].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[2].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[2].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[2].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[2].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[2].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[3].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[3].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[3].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[3].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "pointlights[3].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "dirlight.direction"), light_sun_dir.x, light_sun_dir.y, light_sun_dir.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "dirlight.ambient"), light_sun_amb.x, light_sun_amb.y, light_sun_amb.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "dirlight.diffuse"), light_sun_dif.x, light_sun_dif.y, light_sun_dif.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &njin_res_shader_array[resource_shader_landscape], "dirlight.specular"), light_sun_spc.x, light_sun_spc.y, light_sun_spc.z);

    }
    //--------------------------------------------------------------------------------------------------- 
    // $gameloop
    //--------------------------------------------------------------------------------------------------- 
    // log("njin: timing: fps = %f", game_clocks.framespersecond);
    // log("njin: timing: fps = %f", 1 / game_clocks.deltatime);
    // log("njin: timing: deltatime = %fs", game_clocks.deltatime);
    // log("njin: timing: fixedtimestep = %fs", game_clocks.fixedtimestep);
    char *param = "Thread started!";
    DWORD thread_id;
    // HANDLE thread_handle = CreateThread(0, 0, threadProc, param, 0, &thread_id);
    // CloseHandle(thread_handle);

    njin_input_process(memory, game_clocks, input);
    if (!gameplay_data.is_paused) {
        njin_update_level(memory, game_clocks, input, game_viewport, game_log);
    }
    njin_render(memory, game_clocks, game_viewport);
    
    return;
}
