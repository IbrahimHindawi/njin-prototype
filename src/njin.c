#include "njin.h"

#include "Array_i32.h"
#include "gops.h"
#include "saha.h"
#include "sops.h"
#include "shops.h"

#include "string8_containers.h"
#include "string8slice.h"
#include "string8slice_containers.h"

// meshes
// #include "models/pig.h"
// #include "models/crag.h"
// #include "models/column.h"
// #include "models/angel.h"
// #include "models/circle.h"
// #include "models/column.h"
// #include "models/box.h"
// #include "models/square.h"
// #include "models/wall.h"
// #include "models/ground.h"
// #include "models/sprite.h"
// #include "models/slash.h"
// #include "models/slashf.h"
// #include "models/slashp.h"
// #include "models/slasht.h"
// #include "models/slashu.h"

#define level_name "resources/level_01.csv"
#define level_enemy_name "resources/level_enemy_01.csv"

typedef enum ButtonsOrder ButtonsOrder;
enum ButtonsOrder {
    ButtonTrait,
    ButtonAttack,
    ButtonPower,
    ButtonSpecial,
    ButtonDefense,
    ButtonUltimate,
    ButtonDash,
    ButtonInteract,
    ButtonCount,
};
static_global f32 gpubuffer_buttons_state[ButtonCount];
static_global f32 gpubuffer_buttons_max_state[ButtonCount];

//---------------------------------------------------------------------------------------------------
// resource ids
//---------------------------------------------------------------------------------------------------
typedef enum ResourceMeshId ResourceMeshId;
enum ResourceMeshId {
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
sops_mesh MeshDataArray[resource_mesh_count];

enum ResourceMeshSkinId {
    resource_meshskin_g,
    resource_meshskin_goat,
    resource_meshskin_d,
    resource_meshskin_count,
};
sops_model_skin ModelSkinDataArray[resource_meshskin_count];

enum ResourceAnimId {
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
sops_animation AnimationDataArray[resource_anim_count];

//---------------------------------------------------------------------------------------------------
// entity
//---------------------------------------------------------------------------------------------------
i32 EntityHero = 0;

#define lights_max_count 4
i32 EntityLights[lights_max_count];

gops_action last_stimulus = ActionNone;
f32 down_time = 0.f;

//---------------------------------------------------------------------------------------------------
// $globals
//---------------------------------------------------------------------------------------------------
vec2s const slash_timing = {7.f, 40.f};
vec2s const slashf_timing = {13.f, 38.f};
vec2s const slashp_timing = {22.f, 60.f};
vec2s const slasht_timing = {0.f, 60.f};
vec2s const slashu_timing = {15.f, 75.f};
vec4s cam_pos;

void setupAttackEffect(gops_archetype_slash const *archetype_slash, i32 const index, ResourceMeshId const resource_mesh_id, ResourceShaderId const resource_shader_id, ResourceTextureId const resource_texture_id, vec2s const frame_ranges) {
    archetype_slash->vaos.data[index] = MeshDataArray[resource_mesh_id].vao;
    archetype_slash->idxcounts.data[index] = MeshDataArray[resource_mesh_id].indices_count;
    archetype_slash->shaders.data[index] = ShaderDataArray[resource_shader_id];
    archetype_slash->textures.data[index] = TexDataArray[resource_texture_id];
    archetype_slash->models.data[index] = glms_mat4_identity();
    // archetype_slash->is_active.data[index] = true;
    archetype_slash->frame_ranges.data[index] = frame_ranges;
}

// archetypes
static_global gops_archetype_static *archetype_static = NULL;
static_global gops_archetype_landscape *archetype_landscape = NULL;
static_global gops_archetype_ground *archetype_ground = NULL;
static_global gops_archetype_light *archetype_light = NULL;
static_global gops_archetype_dynamic *archetype_dynamic = NULL;
static_global gops_archetype_gui_bars *archetype_guibars = NULL;
static_global gops_archetype_gui_buttons *archetype_guibuttons = NULL;
static_global gops_archetype_sprite *archetype_sprite = NULL;
static_global gops_archetype_slash *archetype_slash = NULL;

// MVP perspective matrices
mat4s view;
mat4s proj;
vec4s frustum_planes[6];

// MVP orthographic matrices
mat4s guiview;
mat4s guiproj;
mat4s guimodel;

// lightdata
u32 light_vao;
vec4s light_sun_dir;
vec4s light_sun_amb;
vec4s light_sun_dif;
vec4s light_sun_spc;
vec4s backgroundcolor;

vec4s light_pt_pos0;
vec4s light_pt_pos1;
vec4s light_pt_pos2;
vec4s light_pt_pos3;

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
vec4s archetype_dynamic_initial_positions[1024];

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

void game_component_static_allocate(memops_arena *arena) {
    printTimingStart();
    i32 archetype_static_alloc_max_capacity = 0;
    i32 archetype_ground_alloc_max_capacity = 0;
    i32 archetype_landscape_alloc_max_capacity = 0;

    {
    memops_arena_temp outer = memops_arena_temp_begin(arena);

        string8 text = string8_read_file(arena, level_name);
        Array_string8slice lines = string8slice_split_from_string8(arena, text, '\n');

        for (i32 i = 0; i < lines.length; i++) {
            Array_string8slice chunk = string8slice_split(arena, lines.data[i], ',');
            char *name = string8slice_to_cstr_temp(arena, chunk.data[0]);

            if (strcmp(name, "ground") == 0 || strcmp(name, "column") == 0) {
                archetype_ground_alloc_max_capacity += 1;
            } else if (strcmp(name, "angel") == 0 || strcmp(name, "wall") == 0) {
                archetype_static_alloc_max_capacity += 1;
            } else if (strcmp(name, "landscape") == 0) {
                archetype_landscape_alloc_max_capacity += 1;
            } else {
                printf("njin: levelparse: unknown type found\n");
            }
        }

    memops_arena_temp_end(outer);
    }

    // Allocate archetypes using exact required capacities
    archetype_static = gops_archetype_static_allocate(arena, archetype_static_alloc_max_capacity);
    archetype_ground = gops_archetype_ground_allocate(arena, archetype_ground_alloc_max_capacity);
    archetype_light  = gops_archetype_light_allocate(arena, 4);  // still fixed for now
    archetype_landscape = gops_archetype_landscape_allocate(arena, archetype_landscape_alloc_max_capacity);
}

void game_component_static_initialize(memops_arena *arena) {
    printTimingStart();
    {
    memops_arena_temp outer = memops_arena_temp_begin(arena);

        string8 text = string8_read_file(arena, level_name);
        // printf("file contents = \n%s\n", text.data);
        Array_string8slice lines = string8slice_split_from_string8(arena, text, '\n');
        for (i32 i = 0; i < lines.length - 1; i++) {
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
                if (strcmp(name, "ground") == 0) {
                    i32 entityid = gops_entity_data_add(&archetype_ground->entity_data); 
                    // printf("entityid = %d\n", entityid);
                    archetype_ground->gfx_component.vaos.data[entityid] = MeshDataArray[resource_mesh_ground].vao; 
                    archetype_ground->gfx_component.idxcounts.data[entityid] = MeshDataArray[resource_mesh_ground].indices_count; 
                    archetype_ground->gfx_component.shaders.data[entityid] = ShaderDataArray[resource_shader_light]; 
                    archetype_ground->gfx_component.textures.data[entityid] = TexDataArray[resource_tex_checkerfloor]; 
                    archetype_ground->gfx_component.positions.data[entityid] = (vec4s){x, y, z}; 
                    archetype_ground->gfx_component.bounding_radii.data[entityid] = 2.f;
                } else if (strcmp(name, "column") == 0) {
                    i32 entityid = gops_entity_data_add(&archetype_ground->entity_data); 
                    // printf("entityid = %d\n", entityid);
                    archetype_ground->gfx_component.vaos.data[entityid] = MeshDataArray[resource_mesh_column].vao; 
                    archetype_ground->gfx_component.idxcounts.data[entityid] = MeshDataArray[resource_mesh_column].indices_count; 
                    archetype_ground->gfx_component.shaders.data[entityid] = ShaderDataArray[resource_shader_light]; 
                    archetype_ground->gfx_component.textures.data[entityid] = TexDataArray[resource_tex_column]; 
                    archetype_ground->gfx_component.positions.data[entityid] = (vec4s){x, y, z}; 
                    archetype_ground->gfx_component.bounding_radii.data[entityid] = 4.f;
                } else if (strcmp(name, "wall") == 0) {
                    i32 entityid = gops_entity_data_add(&archetype_static->entity_data);
                    archetype_static->game_component.positions.data[entityid] = (vec4s){x, y, z};
                    archetype_static->game_component.rotations.data[entityid] = (vec4s){rx, ry, rz};
                    archetype_static->game_component.scales.data[entityid] = (vec4s){1.f, 1.f, 1.f};
                    archetype_static->game_component.speeds.data[entityid] = .0f;
                    archetype_static->game_component.shapes.data[entityid] = shape_box;
                    archetype_static->dbgstate.vaos.data[entityid] = MeshDataArray[resource_mesh_square].vao;
                    archetype_static->dbgstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_square].indices_count;
                    archetype_static->dbgstate.shaders.data[entityid] = ShaderDataArray[resource_shader_unlit];
                    archetype_static->dbgstate.textures.data[entityid] = TexDataArray[resource_tex_white];
                    archetype_static->gfx_component.vaos.data[entityid] = MeshDataArray[resource_mesh_wall].vao;
                    archetype_static->gfx_component.idxcounts.data[entityid] = MeshDataArray[resource_mesh_wall].indices_count;
                    archetype_static->gfx_component.shaders.data[entityid] = ShaderDataArray[resource_shader_light];
                    archetype_static->gfx_component.textures.data[entityid] = TexDataArray[resource_tex_wall];
                    archetype_static->gfx_component.bounding_radii.data[entityid] = 3.f;
                } else if (strcmp(name, "landscape") == 0) {
                    i32 entityid = gops_entity_data_add(&archetype_landscape->entity_data);
                    archetype_landscape->gfx_landscape_component.positions.data[entityid] = (vec4s){x, y, z};
                    archetype_landscape->gfx_landscape_component.rotations.data[entityid] = (vec4s){rx, ry, rz};
                    archetype_landscape->gfx_landscape_component.scales.data[entityid] = (vec4s){1.f, 1.f, 1.f};
                    archetype_landscape->gfx_landscape_component.bounding_radii.data[entityid] = 100.f;
                    archetype_landscape->gfx_landscape_component.shaders.data[entityid] = ShaderDataArray[resource_shader_landscape];
                    archetype_landscape->gfx_landscape_component.textures_0.data[entityid] = TexDataArray[resource_tex_checkerfloor];
                    archetype_landscape->gfx_landscape_component.textures_1.data[entityid] = TexDataArray[resource_tex_stone];
                    archetype_landscape->gfx_landscape_component.textures_2.data[entityid] = TexDataArray[resource_tex_stone];
                    archetype_landscape->gfx_landscape_component.textures_mask.data[entityid] = TexDataArray[resource_tex_landscape_mask];
                    archetype_landscape->gfx_landscape_component.idxcounts.data[entityid] = MeshDataArray[resource_mesh_landscape].indices_count;
                    archetype_landscape->gfx_landscape_component.vaos.data[entityid] = MeshDataArray[resource_mesh_landscape].vao;
                } else if (strcmp(name, "angel") == 0) {
                    i32 entityid = gops_entity_data_add(&archetype_static->entity_data);
                    archetype_static->game_component.positions.data[entityid] = (vec4s){x, y, z};
                    archetype_static->game_component.scales.data[entityid] = (vec4s){1.f, 1.f, 1.f};
                    archetype_static->game_component.speeds.data[entityid] = .0f;
                    archetype_static->game_component.shapes.data[entityid] = shape_circle;
                    archetype_static->dbgstate.vaos.data[entityid] = MeshDataArray[resource_mesh_circle].vao;
                    archetype_static->dbgstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_circle].indices_count;
                    archetype_static->dbgstate.shaders.data[entityid] = ShaderDataArray[resource_shader_unlit];
                    archetype_static->dbgstate.textures.data[entityid] = TexDataArray[resource_tex_white];
                    archetype_static->gfx_component.vaos.data[entityid] = MeshDataArray[resource_mesh_angel].vao;
                    archetype_static->gfx_component.idxcounts.data[entityid] = MeshDataArray[resource_mesh_angel].indices_count;
                    archetype_static->gfx_component.shaders.data[entityid] = ShaderDataArray[resource_shader_light];
                    archetype_static->gfx_component.textures.data[entityid] = TexDataArray[resource_tex_column];
                    archetype_static->gfx_component.bounding_radii.data[entityid] = 2.f;
                } else {
                    printf("njin: levelparse: unknown type found\n");
                }
            memops_arena_temp_end(inner);
            }
        }
    memops_arena_temp_end(outer);
    }
}

void resource_load(GameMemory *memory) {
    // $skeletal_meshes
    // note(ibrahim): the fragility of the animation system is starting to rear its ugly head...
    // since we are using assimp, the logic doesn't really pick up all the bones in `sops_mesh_skin_setup_render()`
    // but the animation system does `sops_animation_initialize()` picks up all the bones...
    // we'll just use that for now, which creates a dependency on actually having an animation per skinned mesh
    // we should completely re-implement the animation system in a custom format or debug the current one
    // setup GPU data
    // extract animation information with complete boneinfomap
    printTimingStart();
    // sops_model_skin_load(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/anim/charac.fbx");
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
    sops_model_skin_load(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/mesh/Goat.fbx");
    sops_mesh_skin_setup_render(&ModelSkinDataArray[resource_meshskin_goat].meshes.data[0]);
    AnimationDataArray[resource_anim_goat_idle] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/idle.fbx");
    AnimationDataArray[resource_anim_goat_run] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/run.fbx");
    AnimationDataArray[resource_anim_goat_main] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/swipe.fbx");
    AnimationDataArray[resource_anim_goat_shout] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/bash.fbx");
    AnimationDataArray[resource_anim_goat_magic] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/impale.fbx");
    AnimationDataArray[resource_anim_goat_trait] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/trait.fbx");
    AnimationDataArray[resource_anim_goat_power] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/power.fbx");
    AnimationDataArray[resource_anim_goat_dash] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/dash.fbx");
    AnimationDataArray[resource_anim_goat_interact] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/interact.fbx");
    AnimationDataArray[resource_anim_goat_ultimate] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/ulti.fbx");
    printTimingEnd("goat.fbx");
    printTimingStart();
    sops_model_skin_load(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/mesh/taurus.fbx");
    sops_mesh_skin_setup_render(&ModelSkinDataArray[resource_meshskin_d].meshes.data[0]);
    AnimationDataArray[resource_anim_idle] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/idle.fbx");
    AnimationDataArray[resource_anim_run] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/run.fbx");
    AnimationDataArray[resource_anim_main] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/swipe.fbx");
    AnimationDataArray[resource_anim_shout] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/bash.fbx");
    AnimationDataArray[resource_anim_magic] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/impale.fbx");
    AnimationDataArray[resource_anim_trait] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/trait.fbx");
    AnimationDataArray[resource_anim_power] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/power.fbx");
    AnimationDataArray[resource_anim_dash] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/dash.fbx");
    AnimationDataArray[resource_anim_interact] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/interact.fbx");
    AnimationDataArray[resource_anim_ultimate] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/ulti.fbx");
    AnimationDataArray[resource_anim_swipeslow] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/swipeslow.fbx");
    AnimationDataArray[resource_anim_powerslow] = sops_animation_initialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/taurus/anim/powerslow.fbx");
    printTimingEnd("enemy.fbx");

    // $static_meshes
    printTimingStart();
    // i32 m[] = {resource_mesh_circle, resource_mesh_box, resource_mesh_wall, resource_mesh_pig, resource_mesh_crag};
    // MeshDataArray[resource_mesh_pig] = sops_mesh_initialize(pig);
    // MeshDataArray[resource_mesh_crag] = sops_mesh_initialize(crag);
    MeshDataArray[resource_mesh_wall] = sops_mesh_initialize("resources/wall/mesh/wall.fbx");
    MeshDataArray[resource_mesh_column] = sops_mesh_initialize("resources/column/mesh/column.fbx");
    MeshDataArray[resource_mesh_circle] = sops_mesh_initialize("resources/meshes/circle.fbx");
    MeshDataArray[resource_mesh_box] = sops_mesh_initialize("resources/meshes/box.fbx");
    MeshDataArray[resource_mesh_square] = sops_mesh_initialize("resources/meshes/square.fbx");
    MeshDataArray[resource_mesh_ground] = sops_mesh_initialize("resources/meshes/ground.fbx");
    MeshDataArray[resource_mesh_angel] = sops_mesh_initialize("resources/angel/mesh/angel.fbx");
    MeshDataArray[resource_mesh_sprite] = sops_mesh_initialize("resources/meshes/sprite.fbx");
    MeshDataArray[resource_mesh_slash] = sops_mesh_initialize("resources/meshes/slash.fbx");
    MeshDataArray[resource_mesh_slashf] = sops_mesh_initialize("resources/meshes/slashf.fbx");
    MeshDataArray[resource_mesh_slashp] = sops_mesh_initialize("resources/meshes/slashp.fbx");
    MeshDataArray[resource_mesh_slasht] = sops_mesh_initialize("resources/meshes/slasht.fbx");
    MeshDataArray[resource_mesh_slashu] = sops_mesh_initialize("resources/meshes/slashu.fbx");
    MeshDataArray[resource_mesh_landscape] = sops_mesh_initialize("resources/meshes/landscape.fbx");
    // vec4s verts[] = {{1.f, 0.f, 1.f}, {-1.f, 0.f, 1.f}, {0.f, 0.f, 0.f}};;
    visibilitytriangle3 = phops_triangle3_build(3.f, 3.f, .1f);
    MeshDataArray[resource_mesh_triangle] = (sops_mesh) {
        .indices_count = 3,
        .vertices_count = 3 * 3, // 3 points * 3 floats * sizeof(f32)
        .vertices = (f32 *)&visibilitytriangle3,
        .indices = tidx,
    };
    sops_mesh_vao_gen_pos(&MeshDataArray[resource_mesh_triangle]);
    // MeshDataArray[resource_mesh_squab].vao = x->meshes.data[0].vao;
    // MeshDataArray[resource_mesh_squab].indices = x->meshes.data[0].indices.data;
    // MeshDataArray[resource_mesh_squab].indices_count = x->meshes.data[0].indices.length;
    // MeshDataArray[resource_mesh_squab].vertices = (f32 *)x->meshes.data[0].vertices.data->pos;
    // MeshDataArray[resource_mesh_squab].vertices_count = x->meshes.data[0].vertices.length;
    // MeshVAOGen(&MeshDataArray->MeshVAOArray[resource_mesh_crag], &MeshDataArray[resource_mesh_crag]);
    // for (i32 meshiter = 0; meshiter < resource_mesh_count; ++meshiter) {
    //     MeshDataArray[resource_mesh_wall] = sops_mesh_initialize(wall_vertices, sizeofarray(wall_vertices), wall_indices, sizeofarray(wall_indices));
    //     MeshVAOGen(&MeshVAOArray[resource_mesh_wall], &MeshDataArray[resource_mesh_wall]);
    // }
    printTimingEnd("meshes");

    // $textures
    printTimingStart();
    njinTexture texture = {};
    shops_texture_process(&texture, "resources/textures/enemy_diffuse_128.png", &TexDataArray[resource_tex_GanfaulDiff]);
    shops_texture_process(&texture, "resources/textures/hero_diffuse_128.png", &TexDataArray[resource_tex_GanfaulHumanDiff]);
    shops_texture_process(&texture, "resources/textures/Ganfaul_specular_256.png", &TexDataArray[resource_tex_GanfaulSpec]);
    shops_texture_process(&texture, "resources/textures/stone_desat_128.png", &TexDataArray[resource_tex_stone]);
    shops_texture_process(&texture, "resources/textures/white.png", &TexDataArray[resource_tex_white]);
    shops_texture_process(&texture, "resources/textures/grey.png", &TexDataArray[resource_tex_grey]);
    shops_texture_process(&texture, "resources/textures/black.png", &TexDataArray[resource_tex_black]);
    shops_texture_process(&texture, "resources/textures/blueish.png", &TexDataArray[resource_tex_blueish]);
    shops_texture_process(&texture, "resources/textures/blue.png", &TexDataArray[resource_tex_blue]);
    shops_texture_process(&texture, "resources/textures/red.png", &TexDataArray[resource_tex_red]);
    shops_texture_process(&texture, "resources/textures/precast_stone.png", &TexDataArray[resource_tex_checkerfloor]);
    shops_texture_process(&texture, "resources/textures/checker.png", &TexDataArray[resource_tex_checker]);
    shops_texture_process(&texture, "resources/textures/checkerfloorSpec.png", &TexDataArray[resource_tex_checkerSpec]);
    shops_texture_process(&texture, "resources/textures/angel_diffuse_128.png", &TexDataArray[resource_tex_angel]);
    shops_texture_process(&texture, "resources/textures/angel_specular_128.png", &TexDataArray[resource_tex_angelSpec]);
    shops_texture_process(&texture, "resources/textures/button_trait.png", &TexDataArray[resource_gui_button_trait]);
    shops_texture_process(&texture, "resources/textures/button_attack.png", &TexDataArray[resource_gui_button_attack]);
    shops_texture_process(&texture, "resources/textures/button_power.png", &TexDataArray[resource_gui_button_power]);
    shops_texture_process(&texture, "resources/textures/button_special.png", &TexDataArray[resource_gui_button_special]);
    shops_texture_process(&texture, "resources/textures/button_defense.png", &TexDataArray[resource_gui_button_defense]);
    shops_texture_process(&texture, "resources/textures/button_ultimate.png", &TexDataArray[resource_gui_button_ultimate]);
    shops_texture_process(&texture, "resources/textures/button_Blink_29_icon.png", &TexDataArray[resource_gui_button_dash]);
    shops_texture_process(&texture, "resources/textures/button_Degen_Aura_icon.png", &TexDataArray[resource_gui_button_interact]);
    shops_texture_process(&texture, "resources/textures/button_Dark_Pact_icon.png", &TexDataArray[resource_tex_squabDiff]);
    shops_texture_process(&texture, "resources/textures/angel_diffuse_alter_1024.png", &TexDataArray[resource_tex_angel_alter]);
    shops_texture_process(&texture, "resources/textures/fx_sprite_shockwave.png", &TexDataArray[resource_tex_fx_sprite_shockwave]);
    shops_texture_process(&texture, "resources/textures/lucie-travaux-alpha-texture.png", &TexDataArray[resource_tex_slash]);
    shops_texture_process(&texture, "resources/textures/NeoColor.png", &TexDataArray[resource_tex_neo]);
    // shops_texture_process(&texture, "resources/textures/Guts.png", &TexDataArray[resource_tex_guts]);
    // neo-assets
    shops_texture_process(&texture, "resources/wall/tex/wall_diffuse.png", &TexDataArray[resource_tex_wall]);
    shops_texture_process(&texture, "resources/column/tex/column_diffuse.png", &TexDataArray[resource_tex_column]);
    shops_texture_process(&texture, "resources/Goat/tex/Goat_diffuse.png", &TexDataArray[resource_tex_guts]);
    shops_texture_process(&texture, "resources/taurus/tex/taurus_diffuse.png", &TexDataArray[resource_tex_taurus]);
    shops_texture_load_png_mask(&texture, "resources/textures/mask.png", &TexDataArray[resource_tex_landscape_mask]);
    printTimingEnd("textures");

    // $shaders
    printTimingStart();
    shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_gui].id, "resources/shaders/gui.vert.glsl", "resources/shaders/gui.frag.glsl");
    ShaderDataArray[resource_shader_gui].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_gui].name = "gui";
    shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_action].id, "resources/shaders/gui.vert.glsl", "resources/shaders/action.frag.glsl");
    ShaderDataArray[resource_shader_action].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_action].name = "action";
    shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_unlit].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/unlit.frag.glsl");
    ShaderDataArray[resource_shader_unlit].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_unlit].name = "unlit";
    shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_light].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/light.frag.glsl");
    ShaderDataArray[resource_shader_light].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_light].name = "light";
    // shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_skin].id, "resources/shaders/skin.vert.glsl", "resources/shaders/light_mix.frag.glsl");
    shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_skin].id, "resources/shaders/skin.vert.glsl", "resources/shaders/light.frag.glsl");
    ShaderDataArray[resource_shader_skin].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_skin].name = "skin";
    shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_skin_enemy].id, "resources/shaders/skin.vert.glsl", "resources/shaders/light_mix_enemy.frag.glsl");
    ShaderDataArray[resource_shader_skin_enemy].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_skin_enemy].name = "skin_enemy";
    shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_skinunlit].id, "resources/shaders/skin.vert.glsl", "resources/shaders/unlit.frag.glsl");
    ShaderDataArray[resource_shader_skinunlit].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_skinunlit].name = "skin_unlit";
    shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_fx_sprite].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/fx_sprite.frag.glsl");
    ShaderDataArray[resource_shader_fx_sprite].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_fx_sprite].name = "fx_sprite";
    shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_fx_slash].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/fx_slash.frag.glsl");
    ShaderDataArray[resource_shader_fx_slash].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_fx_slash].name = "fx_slash";
    // shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_fs_triangle].id, "resources/shaders/fs_triangle.vert.glsl", "resources/shaders/sobel.frag.glsl");
    // ShaderDataArray[resource_shader_fs_triangle].uniforms = *Map_i32_create(&memory->permanent);
    // ShaderDataArray[resource_shader_fs_triangle].name = "fs_triangle";
    shops_shader_create(&memory->transient, &ShaderDataArray[resource_shader_landscape].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/splat.frag.glsl");
    ShaderDataArray[resource_shader_landscape].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_landscape].name = "landscape";
    // texture units config
    glUseProgram(ShaderDataArray[resource_shader_unlit].id);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_unlit], "uTexture"), 0);
    glUseProgram(ShaderDataArray[resource_shader_light].id);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "material.diffusemap"), 0);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "material.specularmap"), 1);
    glUseProgram(ShaderDataArray[resource_shader_skin].id);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.diffusemap"), 0);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.specularmap"), 1);
    glUseProgram(ShaderDataArray[resource_shader_skin_enemy].id);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin_enemy], "material.diffusemap"), 0);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin_enemy], "material.specularmap"), 1);
    glUseProgram(ShaderDataArray[resource_shader_landscape].id);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "uTex0"), 0);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "uTex1"), 1);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "uTex2"), 2);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "uMask"), 3);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "material.diffusemap"), 4);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "material.specularmap"), 5);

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

void enemy_initialize_entities() {
    for (i32 entity_index = 1; entity_index < archetype_dynamic->entity_data.entity_border; ++entity_index) {
        archetype_dynamic->game_component.scales.data[entity_index] = (vec4s){.5f, .5f, .5f};
        archetype_dynamic->game_component.speeds.data[entity_index] = 1.f;
        archetype_dynamic->game_component.shapes.data[entity_index] = shape_circle;
        archetype_dynamic->dbgstate.vaos.data[entity_index] = MeshDataArray[resource_mesh_circle].vao;
        archetype_dynamic->dbgstate.idxcounts.data[entity_index] = MeshDataArray[resource_mesh_circle].indices_count;
        archetype_dynamic->dbgstate.shaders.data[entity_index] = ShaderDataArray[resource_shader_unlit]; 
        archetype_dynamic->dbgstate.textures.data[entity_index] = TexDataArray[resource_tex_white]; 
        archetype_dynamic->gfx_skin_component.modelskins.data[entity_index] = ModelSkinDataArray[resource_meshskin_d]; 
        archetype_dynamic->gfx_skin_component.skinnedmeshid.data[entity_index] = resource_meshskin_d;
        archetype_dynamic->gfx_skin_component.shaders.data[entity_index] = ShaderDataArray[resource_shader_skin]; 
        archetype_dynamic->gfx_skin_component.textures.data[entity_index] = TexDataArray[resource_tex_taurus]; 
        archetype_dynamic->attribstate.health.data[entity_index] = 100.f; 
        archetype_dynamic->attribstate.maxhealth.data[entity_index] = 100.f; 
        archetype_dynamic->attribstate.damage.data[entity_index] = 10.f; 
        archetype_dynamic->attribstate.alive.data[entity_index] = true; 
        archetype_dynamic->actionstate.action_actuated.data[entity_index] = false; 
        archetype_dynamic->actionstate.action_stimulus.data[entity_index] = false;
        archetype_dynamic->actionstate.action_in_flight.data[entity_index] = false;
        archetype_dynamic->actionstate.action_time.data[entity_index] = 0.f; 
        archetype_dynamic->actionstate.action_reset.data[entity_index] = sops_animation_get_frames(&AnimationDataArray[resource_anim_main]) * .5f; 
        archetype_dynamic->actionstate.animation_time.data[entity_index] = 0.f; 
        archetype_dynamic->actionstate.animation_reset.data[entity_index] = sops_animation_get_frames(&AnimationDataArray[resource_anim_main]);
        archetype_dynamic->actionstate.can_move.data[entity_index] = false;
        archetype_dynamic->actionstate.anim_state_initialized.data[entity_index] = StateIdle;
        archetype_dynamic->actionstate.anim_states.data[entity_index] = StateIdle;
        // archetype_dynamic->actionstate.animators.data[entity_index] = animatorInitialize(&memory->permanent, &AnimationDataArray[resource_anim_idle]);
        archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionMain] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_power], false, false, DamagePierce);
        archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionSpecial] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionDefense] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionDash] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionPower] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionTrait] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionUltimate] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.action_component_payloads.data[entity_index].action_state_fragments.data[ActionInteract] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
    }
}

void enemy_initialize_entities_from_file(GameMemory *memory, const char *level_file) {
    {
    memops_arena_temp outer = memops_arena_temp_begin(&memory->transient);

        string8 text = string8_read_file(&memory->transient, level_file);
        Array_string8slice lines = string8slice_split_from_string8(&memory->transient, text, '\n');

        for (i32 i = 0; i < lines.length - 1; i++) {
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

                float x = strtof(xstr, NULL);
                float y = strtof(ystr, NULL);
                float z = strtof(zstr, NULL);
                i32   g = atoi(gstr);

                // ---- ENTITY PARSE ----
                if (strcmp(name, "enemy") == 0) {
                    // NOTE: you were using i+1 before; is that deliberate?
                    archetype_dynamic->game_component.positions.data[i + 1] = (vec4s){x, y, z};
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

void enemyInitializePositionRectangular() {
    f32 xpos[3] = {-2.f, 0.f, 4.f};
    f32 z = 2.f;
    for (i32 i = 1; i < archetype_dynamic->entity_data.entity_border; ++i) {
        // i32 EntityIndex = gops_entity_data_add(&archetype_dynamic->entity_data);
        archetype_dynamic->game_component.positions.data[i] = (vec4s){xpos[i % 3], 0.f, z};
        if (i % 3 == 0) {
            z += 2.f;
        }
    }
}

void game_component_dynamic_allocate(memops_arena *arena) {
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

    archetype_dynamic = gops_archetype_dynamic_allocate(arena, archetype_dynamic_alloc_max_capacity);

    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_border; ++i) {
        archetype_dynamic->actionstate.animators.data[i] =
            sops_animator_initialize(arena, &AnimationDataArray[resource_anim_goat_idle]);
    }

    archetype_guibars = gops_archetype_gui_bars_allocate(arena, archetype_dynamic_alloc_max_capacity);
    archetype_guibuttons = gops_archetype_gui_buttons_allocate(arena, ButtonCount);
    archetype_sprite = gops_archetype_sprite_allocate(arena, 1);
    archetype_slash = gops_archetype_slash_allocate(arena, archetype_dynamic_alloc_max_capacity);
}

void game_component_dynamic_initialize(GameMemory *memory) {
    backgroundcolor = (vec4s) {.x = 0.f, .y = 0.f, .z = 0.f};

    archetype_guibuttons->entity_data.entity_length = 0;
    archetype_guibuttons->gui_buttons_state.textures.data[0] = TexDataArray[resource_gui_button_trait];
    archetype_guibuttons->gui_buttons_state.textures.data[1] = TexDataArray[resource_gui_button_attack];
    archetype_guibuttons->gui_buttons_state.textures.data[2] = TexDataArray[resource_gui_button_power];
    archetype_guibuttons->gui_buttons_state.textures.data[3] = TexDataArray[resource_gui_button_special];
    archetype_guibuttons->gui_buttons_state.textures.data[4] = TexDataArray[resource_gui_button_defense];
    archetype_guibuttons->gui_buttons_state.textures.data[5] = TexDataArray[resource_gui_button_ultimate];
    archetype_guibuttons->gui_buttons_state.textures.data[6] = TexDataArray[resource_gui_button_dash];
    archetype_guibuttons->gui_buttons_state.textures.data[7] = TexDataArray[resource_gui_button_interact];
    for (i32 i = 0; i < ButtonCount; ++i) {
        gops_entity_data_add(&archetype_guibuttons->entity_data);
    }

    archetype_sprite->entity_data.entity_length = 0;
    gops_entity_data_add(&archetype_sprite->entity_data);
    archetype_sprite->vaos.data[0] = MeshDataArray[resource_mesh_sprite].vao;
    archetype_sprite->idxcounts.data[0] = MeshDataArray[resource_mesh_sprite].indices_count;
    archetype_sprite->shaders.data[0] = ShaderDataArray[resource_shader_fx_sprite];
    archetype_sprite->textures.data[0] = TexDataArray[resource_tex_fx_sprite_shockwave];
    archetype_sprite->models.data[0] = glms_mat4_identity();

    archetype_slash->entity_data.entity_length = 0;
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_border; i++) {
        gops_entity_data_add(&archetype_slash->entity_data);
        if (i == 0) {
            setupAttackEffect(archetype_slash, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
        } else {
            setupAttackEffect(archetype_slash, i, resource_mesh_slashu, resource_shader_fx_slash, resource_tex_slash, slash_timing);
        }
    }

    // dynamic archetype entity id generate
    archetype_dynamic->entity_data.entity_length = 0;
    // Hero is Zero
    EntityHero = gops_entity_data_add(&archetype_dynamic->entity_data);

    // start from 1 coz player already acquired id above ^
    for (i32 i = 1; i < archetype_dynamic->entity_data.entity_border; ++i) { 
        i32 EntityIndex = gops_entity_data_add(&archetype_dynamic->entity_data);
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

    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_border; i++) {
        archetype_dynamic->actionstate.can_move.data[i] = true;
        archetype_dynamic->actionstate.can_rotate.data[i] = true;
    }

    // hero
    // EntityHero = gops_entity_data_add(&archetype_dynamic->entity_data);
        archetype_dynamic->game_component.positions.data[EntityHero] = (vec4s){0.f, 0.f, 0.f};
        archetype_dynamic->game_component.scales.data[EntityHero] = (vec4s){.5f, .5f, .5f};
        // archetype_dynamic->game_component.scales.data[EntityHero] = (vec4s){1.f, 1.f, 1.f};
        archetype_dynamic->game_component.speeds.data[EntityHero] = 8.f;
        archetype_dynamic->game_component.shapes.data[EntityHero] = shape_circle;
        archetype_dynamic->dbgstate.vaos.data[EntityHero] = MeshDataArray[resource_mesh_circle].vao;
        archetype_dynamic->dbgstate.idxcounts.data[EntityHero] = MeshDataArray[resource_mesh_circle].indices_count;
        archetype_dynamic->dbgstate.shaders.data[EntityHero] = ShaderDataArray[resource_shader_unlit];
        archetype_dynamic->dbgstate.textures.data[EntityHero] = TexDataArray[resource_tex_white];

        archetype_dynamic->gfx_skin_component.modelskins.data[EntityHero] = ModelSkinDataArray[resource_meshskin_goat];
        archetype_dynamic->gfx_skin_component.skinnedmeshid.data[EntityHero] = resource_meshskin_goat;
        archetype_dynamic->gfx_skin_component.shaders.data[EntityHero] = ShaderDataArray[resource_shader_skin];
        archetype_dynamic->gfx_skin_component.textures.data[EntityHero] = TexDataArray[resource_tex_guts];

        archetype_dynamic->attribstate.health.data[EntityHero] = 100.f;
        archetype_dynamic->attribstate.maxhealth.data[EntityHero] = 100.f;
        archetype_dynamic->attribstate.damage.data[EntityHero] = 20.f;
        archetype_dynamic->attribstate.alive.data[EntityHero] = true;

        archetype_dynamic->actionstate.action_main_cooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.action_special_cooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.action_defense_cooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.action_dash_cooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.action_power_cooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.action_trait_cooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.action_ultimate_cooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.action_interact_cooldown.data[EntityHero] = 0.f;

        archetype_dynamic->actionstate.action_actuated.data[EntityHero] = false;
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = false;
        archetype_dynamic->actionstate.action_in_flight.data[EntityHero] = false;
        archetype_dynamic->actionstate.action_time.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.action_reset.data[EntityHero] = sops_animation_get_frames(&AnimationDataArray[resource_anim_goat_main]) * .5f;
        archetype_dynamic->actionstate.animation_time.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.animation_reset.data[EntityHero] = sops_animation_get_frames(&AnimationDataArray[resource_anim_goat_main]);
        archetype_dynamic->actionstate.can_move.data[EntityHero] = false;
        archetype_dynamic->actionstate.anim_state_initialized.data[EntityHero] = StateIdle;
        archetype_dynamic->actionstate.anim_states.data[EntityHero] = StateIdle;
        // archetype_dynamic->actionstate.animators.data[EntityHero] = animatorInitialize(&memory->permanent, &AnimationDataArray[resource_anim_goat_idle]);
        archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionMain] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_goat_main], false, false, DamageCleave);
        archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionSpecial] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_goat_magic], false, false, DamageCleave);
        archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionDefense] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_goat_shout], false, false, DamageCleave);
        archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionDash] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_goat_dash], false, false, DamageNone);
        archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionPower] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_goat_power], false, false, DamageCleave);
        archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionTrait] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_goat_trait], false, false, DamageRadial);
        archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionUltimate] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_goat_ultimate], false, false, DamageRadial);
        archetype_dynamic->actionstate.action_component_payloads.data[EntityHero].action_state_fragments.data[ActionInteract] = gops_action_component_fragment_initialize(AnimationDataArray[resource_anim_goat_interact], false, false, DamageNone);

    printTimingStart();
    enemy_initialize_entities();
    // enemyInitializePositionRectangular();
    enemy_initialize_entities_from_file(memory, level_enemy_name);
    // cache initial positions
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        archetype_dynamic_initial_positions[i] = archetype_dynamic->game_component.positions.data[i];
    }
    printTimingEnd("config entities");


    // light_sun_dir = (vec4s) {0.3f, -1.0f, -0.3f};
    // light_sun_dif = (vec4s) {1.0f, 0.9f, 0.6}; light_sun_dif = glms_vec3_scale(light_sun_dif, 0.7f);
    light_sun_dir = (vec4s) {.4f, -1.0f, -.6f};
    light_sun_dif = (vec4s) {0.65f, 0.85f, 1.0f}; light_sun_dif = glms_vec4_scale(light_sun_dif, 1.0f);
    light_sun_amb = (vec4s) {0.34f, 0.27f, 0.40f}; light_sun_amb = glms_vec4_scale(light_sun_amb, 1.0f);
    light_sun_spc = (vec4s) {1.0f, 1.0f, 1.0f}; light_sun_spc = glms_vec4_scale(light_sun_spc, 0.0f);

    archetype_light->entity_data.entity_length = 0;
    light_pt_pos0 = (vec4s) {4.f, 3.f, 4.f};
    EntityLights[0] = gops_gfx_component_initialize(&archetype_light->entity_data, &archetype_light->gfx_component, light_pt_pos0, (vec4s) {0.f, 0.f, 0.f}, (vec4s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    light_pt_pos1 = (vec4s) {-4.f, 3.f, 4.f};
    EntityLights[1] = gops_gfx_component_initialize(&archetype_light->entity_data, &archetype_light->gfx_component, light_pt_pos1, (vec4s) {0.f, 0.f, 0.f}, (vec4s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    light_pt_pos2 = (vec4s) {1.f, 3.f, -1.f};
    EntityLights[2] = gops_gfx_component_initialize(&archetype_light->entity_data, &archetype_light->gfx_component, light_pt_pos2, (vec4s) {0.f, 0.f, 0.f}, (vec4s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    light_pt_pos3 = (vec4s) {-1.f, 3.f, -1.f};
    EntityLights[3] = gops_gfx_component_initialize(&archetype_light->entity_data, &archetype_light->gfx_component, light_pt_pos3, (vec4s) {0.f, 0.f, 0.f}, (vec4s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);


    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        archetype_dynamic->gfx_skin_component.models.data[i] = glms_mat4_identity();
    }
    for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
        archetype_static->gfx_component.models.data[i] = glms_mat4_identity();
    }
    for (i32 i = 0; i < archetype_guibars->entity_data.entity_length; ++i) {
        archetype_guibars->guibarsstate.models.data[i] = glms_mat4_identity();
    }
    for (i32 i = 0; i < ButtonCount; ++i) {
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_mat4_identity();
    }

    // MVP
    view = glms_mat4_identity();
    proj = glms_mat4_identity();

    guiview = glms_mat4_identity();
    guiproj = glms_mat4_identity();
    guimodel = glms_mat4_identity();

    archetype_guibars->entity_data.entity_length = archetype_dynamic->entity_data.entity_border;

    // gridUpdateEntities(archetype_dynamic, gridcellsize);
    // MapIterator_Array_i32 griditerator = MapIterator_Array_i32_create(grid);
    // while (MapIterator_Array_i32_next(&griditerator)) {
    //     const char *name = griditerator.key;
    //     i32 *data = griditerator.val.data;
    //     u64 border = griditerator.val.border;
    //     u64 id = griditerator.val.length;
    //     printf("arr = %p, %llu, %llu\n", data, border, id);
    // }

    // printf("njin: archetype_dynamic.entity_length = %d\n", archetype_dynamic->entity_data.entity_length);
    // printf("njin: archetype_static.entity_length = %d\n", archetype_static->entity_data.entity_length);
    // printf("njin: states initialization: complete\n");
    // puts("");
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

void createSceneFBO(GLuint* fbo, GLuint* colorTex, GLuint* normalTex, GLuint* depthTex, int W, int H) {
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


void njin_update_and_render(GameMemory *memory, GameClocks gameclocks, GameInput *input, GameViewport gameviewport, Log *gamelog, FramebufferPayload *game_framebuffer_payload) {
    //---------------------------------------------------------------------------------------------------
    // $initialize
    //---------------------------------------------------------------------------------------------------
    if (!memory->initialized) {
        memory->initialized = true;
        resource_load(memory);
        game_component_static_allocate(&memory->permanent);
        game_component_static_initialize(&memory->permanent);
        game_component_dynamic_allocate(&memory->permanent);
        game_component_dynamic_initialize(memory);
#ifdef MRT
        createSceneFBO(&game_framebuffer_payload->fbo, &game_framebuffer_payload->color_tex, &game_framebuffer_payload->normal_tex, &game_framebuffer_payload->depth_tex, gameviewport.width, gameviewport.height);
        glGenVertexArrays(1, &game_framebuffer_payload->fsVAO);
#endif
        // $light_config
        glUseProgram(ShaderDataArray[resource_shader_light].id);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].ambient"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].diffuse"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.direction"), light_sun_dir.x, light_sun_dir.y, light_sun_dir.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.ambient"), light_sun_amb.x, light_sun_amb.y, light_sun_amb.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.diffuse"), light_sun_dif.x, light_sun_dif.y, light_sun_dif.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.specular"), light_sun_spc.x, light_sun_spc.y, light_sun_spc.z);

        glUseProgram(ShaderDataArray[resource_shader_skin].id);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].ambient"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].diffuse"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.direction"), light_sun_dir.x, light_sun_dir.y, light_sun_dir.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.ambient"), light_sun_amb.x, light_sun_amb.y, light_sun_amb.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.diffuse"), light_sun_dif.x, light_sun_dif.y, light_sun_dif.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.specular"), light_sun_spc.x, light_sun_spc.y, light_sun_spc.z);

        glUseProgram(ShaderDataArray[resource_shader_landscape].id);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].ambient"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].diffuse"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].constant"), 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].linear"), 0.09f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].quadratic"), 0.032f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "dirlight.direction"), light_sun_dir.x, light_sun_dir.y, light_sun_dir.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "dirlight.ambient"), light_sun_amb.x, light_sun_amb.y, light_sun_amb.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "dirlight.diffuse"), light_sun_dif.x, light_sun_dif.y, light_sun_dif.z);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "dirlight.specular"), light_sun_spc.x, light_sun_spc.y, light_sun_spc.z);

    }
    //--------------------------------------------------------------------------------------------------- 
    // $gameloop
    //--------------------------------------------------------------------------------------------------- 
    // log("njin: timing: fps = %f", gameclocks.framespersecond);
    // log("njin: timing: fps = %f", 1 / gameclocks.deltatime);
    // log("njin: timing: deltatime = %fs", gameclocks.deltatime);
    // log("njin: timing: fixedtimestep = %fs", gameclocks.fixedtimestep);
    char *param = "Thread started!";
    DWORD thread_id;
    // HANDLE thread_handle = CreateThread(0, 0, threadProc, param, 0, &thread_id);
    // CloseHandle(thread_handle);

    //--------------------------------------------------------------------------------------------------- 
    // $input
    //--------------------------------------------------------------------------------------------------- 
    // run only on index zero (which is keyboard)
    archetype_dynamic->game_component.velocities.data[EntityHero].x = 0.f;
    archetype_dynamic->game_component.velocities.data[EntityHero].z = 0.f;
    const f32 speed = archetype_dynamic->game_component.speeds.data[EntityHero];
    // controllerindex[0] is keyboard, 1..4 is controllers
    for (i32 controllerindex = 1; controllerindex < sizeofarray(input->Controllers); ++controllerindex) {
        if (input->Controllers[controllerindex].IsAnalogue && input->Controllers[controllerindex].IsConnected) {
            // attackstimulus[EntityHero] = input->Controllers[controllerindex].RightShoulder.EndedDown;
            vec3s rotated_input = (vec3s){input->Controllers[controllerindex].StickAverage.x, 0.f, input->Controllers[controllerindex].StickAverage.z};
            // log("{%f, %f, %f}", rotated_input.x, rotated_input.y, rotated_input.z);
            rotated_input.z *= -1.f;
            rotated_input = glms_vec3_rotate(rotated_input, glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
            // archetype_dynamic->game_component.velocities.data[EntityHero].x = input->Controllers[controllerindex].StickAverage.x * speed;
            // archetype_dynamic->game_component.velocities.data[EntityHero].z = input->Controllers[controllerindex].StickAverage.z * speed;
            archetype_dynamic->game_component.velocities.data[EntityHero].x = rotated_input.x * speed * gameclocks.deltatime;
            archetype_dynamic->game_component.velocities.data[EntityHero].z = rotated_input.z * speed * gameclocks.deltatime;
        }
    }
    // this would have to be remapped to WASD if different buttons are to be used on the controller
    if (input->Controllers[0].Left.EndedDown) {
        archetype_dynamic->game_component.velocities.data[EntityHero].x = -speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Right.EndedDown) {
        archetype_dynamic->game_component.velocities.data[EntityHero].x = speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Up.EndedDown) {
        archetype_dynamic->game_component.velocities.data[EntityHero].z = -speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Down.EndedDown) {
        archetype_dynamic->game_component.velocities.data[EntityHero].z = speed * gameclocks.deltatime;
    }
    // BUG: fix this to work with controller, maybe switch between kb/ctrlr mode or just make two separate modes that we switch between
    // archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = input->Controllers[0].RightShoulder.EndedDown;

    archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionNone;
    // mouse
    if (input->MouseButtons[mouse_left].EndedDown) {
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionMain;
    }
    if (input->MouseButtons[mouse_right].EndedDown) {
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionPower;
    }
    // keyboard/controller
    if (AllInputControllersKeyBoolTest(RightShoulder)) { // R
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionUltimate;
    } 
    if (AllInputControllersKeyBoolTest(LeftShoulder)) { // Q
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionTrait;
    } 
    if (AllInputControllersKeyBoolTest(A)) { // Space
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionDash;
    } 
    if (AllInputControllersKeyBoolTest(B)) { // LShift
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionDefense;
    } 
    if (AllInputControllersKeyBoolTest(X)) { // LeftClick
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionMain;
    } 
    if (AllInputControllersKeyBoolTest(Y)) { // E
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionSpecial;
    } 
    if (AllInputControllersKeyBoolTest(Back)) {
        game_component_dynamic_initialize(memory);
    }
    if (AllInputControllersKeyAnalogueTest(LeftTrigger)) {
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionInteract;
    }
    if (AllInputControllersKeyAnalogueTest(RightTrigger)) {
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionPower;
    }
    // if (last_stimulus == archetype_dynamic->actionstate.action_stimulus.data[EntityHero]) {
    if (last_stimulus != ActionNone) {
        // printf("proc'd stimulus\n");
        archetype_dynamic->actionstate.action_stimulus.data[EntityHero] = ActionNone;
        // if (down_time >= 0.f) {
        //     archetype_dynamic->actionstate.action_states.data[EntityHero] = ActionNone;
        // }
    }
    // down_time -= gameclocks.fixedtimestep;

    // log(gamelog, "LeftTrigger = %d\n", input->Controllers[0].LeftTrigger);
    // log(gamelog, "RightTrigger = %d\n", input->Controllers[0].RightTrigger);
    // in case of keyboard input for movement
    if (glms_vec4_norm(archetype_dynamic->game_component.velocities.data[EntityHero]) > 0.f && (input->Controllers[0].Left.EndedDown || input->Controllers[0].Right.EndedDown || input->Controllers[0].Up.EndedDown || input->Controllers[0].Down.EndedDown)) {
        vec4s hero_velocity = archetype_dynamic->game_component.velocities.data[EntityHero];
        vec3s rotation = glms_vec3_rotate((vec3s){hero_velocity.x, hero_velocity.y, hero_velocity.z}, glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
        archetype_dynamic->game_component.velocities.data[EntityHero] = (vec4s){rotation.x, rotation.y, rotation.z};
    }
    // log("%f, %f, %f", archetype_dynamic->game_component.velocities.data[0].x, archetype_dynamic->game_component.velocities.data[0].y, archetype_dynamic->game_component.velocities.data[0].z);

    //--------------------------------------------------------------------------------------------------- 
    // $update
    //--------------------------------------------------------------------------------------------------- 
    // $ai
    //---------------------------------------------------------------------------------------------------
    //// // result = amplitude * sin(period * (x + phase)) + vertical
    //// f32 period = (2.f * Pi) / 8;
    //// f32 result = sin(gameclocks.timeelapsed * 0.001 * period) * archetype_dynamic->game_component.speeds.data[EntityEnemy0] * gameclocks.deltatime;
    //// archetype_dynamic->game_component.velocities.data[EntityEnemy0].x = result;
    //// // printf("result = %f\n", result);
    //// // printf("timeel= %llu\n", gameclocks.timeelapsed);
    //// // printf("EntityHero vel = {%f, %f, %f}\n", archetype_dynamic->game_component.velocities.data[EntityHero].x, game_component->velocities.data[EntityHero].y, game_component->velocities.data[EntityHero].z);
    //// // rot += 0.1f;
    //// static f32 val;
    //// val += 1.0f;
    //// // archetype_dynamic->game_component.rotations.data[EntityEnemy0].x = glm_rad(val);
    //// // archetype_dynamic->game_component.rotations.data[EntityEnemy0].y = glm_rad(val);
    //// // archetype_dynamic->game_component.rotations.data[EntityEnemy0].z = glm_rad(val);
    f32 const enemy_aggro_radius = 1.f;
    f32 const enemy_attack_range = 2.f;
    f32 const enemy_return_satisfied_distance = 1.f;
    for (i32 i = 1; i < archetype_dynamic->entity_data.entity_length; ++i) {
        vec4s hero_pos = archetype_dynamic->game_component.positions.data[EntityHero];
        vec4s enemy_pos = archetype_dynamic->game_component.positions.data[i];
        vec4s enemy_to_hero = glms_vec4_sub(hero_pos, enemy_pos);
        f32 distance_enemy_to_hero = glms_vec4_norm(enemy_to_hero);
        if (distance_enemy_to_hero < enemy_aggro_radius) {
            vec4s enemy_to_hero_direction = glms_vec4_normalize(enemy_to_hero);
            archetype_dynamic->game_component.velocities.data[i] = enemy_to_hero_direction;
            if (distance_enemy_to_hero < enemy_attack_range) {
                archetype_dynamic->actionstate.action_stimulus.data[i] = ActionMain;
            } else {
                archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
            }
        } else {
            vec4s enemy_to_initpos = glms_vec4_sub(archetype_dynamic_initial_positions[i], enemy_pos);
            if (glms_vec4_norm(enemy_to_initpos) < enemy_return_satisfied_distance) {
                archetype_dynamic->game_component.velocities.data[i] = (vec4s){0.f};
            } else {
                vec4s enemy_to_initpos_dir = glms_vec4_normalize(enemy_to_initpos);
                archetype_dynamic->game_component.velocities.data[i] = enemy_to_initpos_dir;
            }
        }
    }

    // archetype_dynamic->actionstate.action_stimulus.data[EntityEnemy2] = true;

    // $statemachine
    //---------------------------------------------------------------------------------------------------
    // log(gamelog, "animationduration[punch] %f", AnimationDataArray[resource_anim_main].duration);
    // log(gamelog, "animationduration[idle] %f", AnimationDataArray[resource_anim_idle].duration);
    // log(gamelog, "animationduration[shout] %f", animationShout->duration);
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        // $statmachineinputs
        f32 const speed = glms_vec4_norm(glms_vec4_normalize(archetype_dynamic->game_component.velocities.data[i]));
        // log(gamelog, "speed[%d] = %f", i, speed);
        if (speed == 0.f && archetype_dynamic->actionstate.action_in_flight.data[i] == ActionNone) {
            archetype_dynamic->actionstate.anim_states.data[i] = StateIdle;
            archetype_dynamic->actionstate.action_states.data[i] = ActionNone;
        }
        if (speed > 0.f && archetype_dynamic->actionstate.action_in_flight.data[i] == ActionNone) {
            archetype_dynamic->actionstate.anim_states.data[i] = StateRun;
            archetype_dynamic->actionstate.action_states.data[i] = ActionNone;
        }
        // archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
        // archetype_dynamic->actionstate.action_states.data[i] = archetype_dynamic->actionstate.action_stimulus.data[i];
        switch (archetype_dynamic->actionstate.action_stimulus.data[i]) {
            case ActionMain: {
                if (archetype_dynamic->actionstate.action_main_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    archetype_dynamic->actionstate.action_states.data[i] = archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionSpecial: {
                if (archetype_dynamic->actionstate.action_special_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    archetype_dynamic->actionstate.action_states.data[i] = archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionDefense: {
                if (archetype_dynamic->actionstate.action_defense_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    archetype_dynamic->actionstate.action_states.data[i] = archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionDash: {
                if (archetype_dynamic->actionstate.action_dash_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    archetype_dynamic->actionstate.action_states.data[i] = archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionPower: {
                if (archetype_dynamic->actionstate.action_power_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    archetype_dynamic->actionstate.action_states.data[i] = archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionTrait: {
                if (archetype_dynamic->actionstate.action_trait_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    archetype_dynamic->actionstate.action_states.data[i] = archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionInteract: {
                if (archetype_dynamic->actionstate.action_interact_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    archetype_dynamic->actionstate.action_states.data[i] = archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            case ActionUltimate: {
                if (archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.anim_states.data[i] = StateAction;
                    archetype_dynamic->actionstate.action_states.data[i] = archetype_dynamic->actionstate.action_stimulus.data[i];
                }
            } break;
            default: {
            } break;
        }
        // $animationstatmachine
        switch (archetype_dynamic->actionstate.anim_states.data[i]) {
            case StateIdle: {
                if (archetype_dynamic->actionstate.anim_state_initialized.data[i] != StateIdle) {
                    archetype_dynamic->actionstate.anim_state_initialized.data[i] = StateIdle;
                    archetype_dynamic->actionstate.animators.data[i].current_animation = &AnimationDataArray[resource_anim_goat_idle];
                    archetype_dynamic->actionstate.animators.data[i].current_animation_time = AnimationDataArray[resource_anim_goat_idle].duration;
                }
                archetype_dynamic->actionstate.can_move.data[i] = true;
                archetype_dynamic->actionstate.can_rotate.data[i] = true;
                // log("[%d]state:idle          ", i);
            } break;
            case StateRun: {
                if (archetype_dynamic->actionstate.anim_state_initialized.data[i] != StateRun) {
                    archetype_dynamic->actionstate.anim_state_initialized.data[i] = StateRun;
                    archetype_dynamic->actionstate.animators.data[i].current_animation = &AnimationDataArray[resource_anim_goat_run];
                    archetype_dynamic->actionstate.animators.data[i].current_animation_time = AnimationDataArray[resource_anim_goat_run].duration;
                }
                archetype_dynamic->actionstate.can_move.data[i] = true;
                archetype_dynamic->actionstate.can_rotate.data[i] = true;
                // log("[%d]state:run           ", i);
           } break;
            case StateAction: {
                if (archetype_dynamic->actionstate.anim_state_initialized.data[i] != StateAction) {
                    archetype_dynamic->actionstate.anim_state_initialized.data[i] = StateAction;
                    switch (archetype_dynamic->actionstate.action_stimulus.data[i]) {
                        case ActionMain: {
                            if (archetype_dynamic->actionstate.action_main_cooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.action_states.data[i] = ActionMain;
                                gops_action_component_integrate(i, &archetype_dynamic->actionstate, ActionMain);
                                archetype_dynamic->actionstate.action_main_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonAttack];
                                archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                if (i == 0) {
                                    setupAttackEffect(archetype_slash, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
                                } else {
                                    setupAttackEffect(archetype_slash, i, resource_mesh_slashp, resource_shader_fx_slash, resource_tex_slash, slashu_timing);
                                }
                                // setupAttackEffect(archetype_slash, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
                                archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionMain: %d proc", archetype_dynamic->actionstate.action_states.data[EntityHero]);
                                // note(ibrahim): speed = 0 in case action needs to stop pushing
                                // archetype_dynamic->game_component.speeds.data[i] = 0.f;
                            }
                            // archetype_dynamic->actionstate.action_states.data[i] = ActionMain;
                            // gops_action_component_integrate(i, &archetype_dynamic->actionstate, ActionMain);
                            // log("[%d]actionstate:actionprimary ", i);
                        } break;
                        case ActionSpecial: {
                            if (archetype_dynamic->actionstate.action_special_cooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.action_states.data[i] = ActionSpecial;
                                gops_action_component_integrate(i, &archetype_dynamic->actionstate, ActionSpecial);
                                archetype_dynamic->actionstate.action_special_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonSpecial];
                                archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                // log(gamelog, "EntityHero: ActionSpecial: %d proc", archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // archetype_dynamic->actionstate.action_states.data[i] = ActionSpecial;
                            // gops_action_component_integrate(i, &archetype_dynamic->actionstate, ActionSpecial);
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDefense: {
                            if (archetype_dynamic->actionstate.action_defense_cooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.action_states.data[i] = ActionDefense;
                                gops_action_component_integrate(i, &archetype_dynamic->actionstate, ActionDefense);
                                archetype_dynamic->actionstate.action_defense_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonDefense];
                                archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                setupAttackEffect(archetype_slash, i, resource_mesh_slashf, resource_shader_fx_slash, resource_tex_slash, slashf_timing);
                                archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionDefense: %d proc", archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDash: {
                            if (archetype_dynamic->actionstate.action_dash_cooldown.data[i] <= 0.f) {
                                // printf("I just executed action_dash_cooldown!");
                                archetype_dynamic->actionstate.action_states.data[i] = ActionDash;
                                gops_action_component_integrate(i, &archetype_dynamic->actionstate, ActionDash);
                                archetype_dynamic->actionstate.action_dash_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonDash];
                                archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                // log(gamelog, "EntityHero: ActionDash: %d proc", archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionPower: {
                            if (archetype_dynamic->actionstate.action_power_cooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.action_states.data[i] = ActionPower;
                                gops_action_component_integrate(i, &archetype_dynamic->actionstate, ActionPower);
                                archetype_dynamic->actionstate.action_power_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonPower];
                                archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                setupAttackEffect(archetype_slash, i, resource_mesh_slashp, resource_shader_fx_slash, resource_tex_slash, slashp_timing);
                                archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionPower: %d proc", archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionTrait: {
                            if (archetype_dynamic->actionstate.action_trait_cooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.action_states.data[i] = ActionTrait;
                                gops_action_component_integrate(i, &archetype_dynamic->actionstate, ActionTrait);
                                archetype_dynamic->actionstate.action_trait_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonTrait];
                                archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                archetype_sprite->is_active.data[i] = true;
                                setupAttackEffect(archetype_slash, i, resource_mesh_slasht, resource_shader_fx_slash, resource_tex_slash, slasht_timing);
                                archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionTrait: %d proc", archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionInteract: {
                            if (archetype_dynamic->actionstate.action_interact_cooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.action_states.data[i] = ActionInteract;
                                gops_action_component_integrate(i, &archetype_dynamic->actionstate, ActionInteract);
                                archetype_dynamic->actionstate.action_interact_cooldown.data[i] = 10.f;
                                archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                // log(gamelog, "EntityHero: ActionInteract: %d proc", archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionUltimate: {
                            if (archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.action_states.data[i] = ActionUltimate;
                                gops_action_component_integrate(i, &archetype_dynamic->actionstate, ActionUltimate);
                                archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] = gpubuffer_buttons_max_state[ButtonUltimate];
                                archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
                                setupAttackEffect(archetype_slash, i, resource_mesh_slashu, resource_shader_fx_slash, resource_tex_slash, slashu_timing);
                                archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionUltimate: %d proc", archetype_dynamic->actionstate.action_states.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionNone: {
                            archetype_dynamic->actionstate.action_states.data[i] = ActionNone;
                            // warning! test this case
                            // archetype_dynamic->actionstate.action_states.data[i] = ActionNone;
                            // log("[%d]actionstate:actionnone    ", i);
                        } break;
                        default: {
                        } break;
                    }
                }
                if (archetype_dynamic->actionstate.action_states.data[i] != archetype_dynamic->actionstate.action_stimulus.data[i]) {
                    archetype_dynamic->actionstate.action_in_flight.data[i] = archetype_dynamic->actionstate.action_states.data[i];
                }
                // log(gamelog, "[%d]state:action        ", i);
            } break;
            default: {
            } break;
        }
    }
    // log action_states
    log(gamelog, "[EntityHero]");
    log(gamelog, "action_stimulus: %d", archetype_dynamic->actionstate.action_stimulus.data[EntityHero]);
    log(gamelog, "action_states: %d", archetype_dynamic->actionstate.action_states.data[EntityHero]);
    log(gamelog, "action_in_flight: %d", archetype_dynamic->actionstate.action_in_flight.data[EntityHero]);
    log(gamelog, "action_actuated: %d", archetype_dynamic->actionstate.action_actuated.data[EntityHero]);
    log(gamelog, "animation_time: %f", archetype_dynamic->actionstate.animation_time.data[EntityHero]);
    log(gamelog, "animation_reset: %f", archetype_dynamic->actionstate.animation_reset.data[EntityHero]);
    log(gamelog, "action_time: %f", archetype_dynamic->actionstate.action_time.data[EntityHero]);
    log(gamelog, "action_reset: %f", archetype_dynamic->actionstate.action_reset.data[EntityHero]);
    log(gamelog, "currentanimation_time: %f", archetype_dynamic->actionstate.animators.data[EntityHero].currentanimation_time);
    log(gamelog, "+-------------------------+");

    // $advancetimers
    //---------------------------------------------------------------------------------------------------
    // for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
    //     if (archetype_dynamic->actionstate.action_in_flight.data[i] > ActionNone) {
    //         archetype_dynamic->actionstate.animation_time.data[i] += gameclocks.deltatime;
    //         archetype_dynamic->actionstate.action_time.data[i] += gameclocks.deltatime;
    //     }
    // }

    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        switch (archetype_dynamic->actionstate.action_in_flight.data[i]) {
            case ActionNone: {
            } break;
            case ActionMain: {
                // if (archetype_dynamic->actionstate.action_main_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animation_time.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.action_time.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionSpecial: {
                // if (archetype_dynamic->actionstate.action_special_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animation_time.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.action_time.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionDefense: {
                // if (archetype_dynamic->actionstate.action_defense_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animation_time.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.action_time.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionDash: {
                // if (archetype_dynamic->actionstate.action_dash_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animation_time.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.action_time.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionPower: {
                // if (archetype_dynamic->actionstate.action_power_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animation_time.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.action_time.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionTrait: {
                // if (archetype_dynamic->actionstate.action_trait_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animation_time.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.action_time.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionUltimate: {
                // if (archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animation_time.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.action_time.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionInteract: {
                // if (archetype_dynamic->actionstate.action_interact_cooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animation_time.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.action_time.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionCount: {
                __debugbreak();
            } break;
        }
    }
    // log cooldowns
    // log(gamelog, "state:action[%d]        ", archetype_dynamic->actionstate.action_states.data[0]);
    // log(gamelog, "EntityHero: main = %f", archetype_dynamic->actionstate.action_main_cooldown.data[0]);
    // log(gamelog, "EntityHero: special = %f", archetype_dynamic->actionstate.action_special_cooldown.data[0]);
    // log(gamelog, "EntityHero: defense = %f", archetype_dynamic->actionstate.action_defense_cooldown.data[0]);
    // log(gamelog, "EntityHero: dash = %f", archetype_dynamic->actionstate.action_dash_cooldown.data[0]);
    // log(gamelog, "EntityHero: power = %f", archetype_dynamic->actionstate.action_power_cooldown.data[0]);
    // log(gamelog, "EntityHero: trait = %f", archetype_dynamic->actionstate.action_trait_cooldown.data[0]);
    // log(gamelog, "EntityHero: ultimate = %f", archetype_dynamic->actionstate.action_ultimate_cooldown.data[0]);
    // log(gamelog, "EntityHero: interact = %f", archetype_dynamic->actionstate.action_interact_cooldown.data[0]);
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        archetype_dynamic->actionstate.action_main_cooldown.data[i]  = glm_clamp(archetype_dynamic->actionstate.action_main_cooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonAttack]);
        archetype_dynamic->actionstate.action_special_cooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.action_special_cooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonSpecial]);
        archetype_dynamic->actionstate.action_defense_cooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.action_defense_cooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDefense]);
        archetype_dynamic->actionstate.action_dash_cooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.action_dash_cooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDash]);
        archetype_dynamic->actionstate.action_power_cooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.action_power_cooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonPower]);
        archetype_dynamic->actionstate.action_trait_cooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.action_trait_cooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonTrait]);
        archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.action_ultimate_cooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonUltimate]);
        archetype_dynamic->actionstate.action_interact_cooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.action_interact_cooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonInteract]);
    }

    // $damage
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        if (archetype_dynamic->actionstate.action_in_flight.data[i] > ActionNone) {
            damageProcessType(&memory->permanent, archetype_dynamic, i, archetype_dynamic->actionstate.action_in_flight.data[i]);
        }
    }

    // if (archetype_dynamic->actionstate.action_in_flight.data[EntityHero] == ActionMain) {
    //     printf("hero is action main\n");
    //     __debugbreak();
    // }

    // $reset
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        if (archetype_dynamic->actionstate.animation_time.data[i] >= archetype_dynamic->actionstate.animation_reset.data[i]) {
            archetype_dynamic->actionstate.animation_time.data[i] = 0.f;
            archetype_dynamic->actionstate.action_in_flight.data[i] = ActionNone;
            archetype_dynamic->actionstate.action_time.data[i] = 0.f;
            archetype_dynamic->actionstate.action_actuated.data[i] = false;
            archetype_dynamic->actionstate.action_stimulus.data[i] = ActionNone;
            // archetype_sprite->is_active.data[i] = false;
            // down_time = 1.f;
        }

        f32 action_time = archetype_dynamic->actionstate.action_time.data[i];
		f32 action_reset = archetype_dynamic->actionstate.action_reset.data[i];
        if ((archetype_dynamic->actionstate.action_time.data[i] >= archetype_dynamic->actionstate.action_reset.data[i])) {
            archetype_dynamic->actionstate.action_time.data[i] = 0.f;
            // archetype_dynamic->actionstate.action_actuated.data[i] = false;
        }
    }
    last_stimulus = archetype_dynamic->actionstate.action_stimulus.data[EntityHero];

    // $death
    //---------------------------------------------------------------------------------------------------
    // log("health[EntityHero] = %f", archetype_dynamic->attribstate.health.data[EntityHero]);
    // log("health[EntityEnemy0] = %f", archetype_dynamic->attribstate.health.data[1]);
    // log("health[EntityEnemy1] = %f", archetype_dynamic->attribstate.health.data[2]);
    // log("health[EntityEnemy2] = %f", archetype_dynamic->attribstate.health.data[3]);
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        // printf("health[%d] = %f\n", i, archetype_dynamic->attribstate.health.data[i]);
        if (archetype_dynamic->attribstate.health.data[i] == 0.f) {
            archetype_dynamic->game_component.positions.data[i] = (vec4s){1000.f, 1000.f, 1000.f};
        }
    }

    // $integration
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        if (archetype_dynamic->actionstate.can_move.data[i]) {
            archetype_dynamic->game_component.velocities.data[i] = glms_vec4_normalize(archetype_dynamic->game_component.velocities.data[i]);
            // printf("delta = %f\n", gameclocks.deltatime);
            // printf("speed = %f\n", archetype_dynamic->game_component.speeds.data[i]);
            // printf("speed x delta = %f\n", archetype_dynamic->game_component.speeds.data[i] * gameclocks.deltatime);
            archetype_dynamic->game_component.velocities.data[i] = glms_vec4_scale(archetype_dynamic->game_component.velocities.data[i], archetype_dynamic->game_component.speeds.data[i] * gameclocks.deltatime);
            archetype_dynamic->game_component.positions.data[i] = glms_vec4_add(archetype_dynamic->game_component.positions.data[i], archetype_dynamic->game_component.velocities.data[i]);
        }
        if (archetype_dynamic->actionstate.can_rotate.data[i]) {
            gameStateSetAngleToVelocity(&archetype_dynamic->game_component, i);
        }
        if (archetype_dynamic->actionstate.action_in_flight.data[i] == ActionDash) {
        }
    }

    // log(gamelog, "EntityHero velocity = %f, %f, %f", archetype_dynamic->game_component.velocities.data[EntityHero].x, archetype_dynamic->game_component.velocities.data[EntityHero].y, archetype_dynamic->game_component.velocities.data[EntityHero].z);
    // log(gamelog, "EntityHero rotation = %f, %f, %f", archetype_dynamic->game_component.rotations.data[EntityHero].x, archetype_dynamic->game_component.rotations.data[EntityHero].y, archetype_dynamic->game_component.rotations.data[EntityHero].z);
    if (archetype_dynamic->actionstate.action_states.data[EntityHero] == ActionDash) {
        vec3s dash_direction_step = (vec3s){0.f, 0.f, 1.f};
        dash_direction_step = glms_vec3_rotate(dash_direction_step, archetype_dynamic->game_component.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dash_direction_step = glms_vec3_normalize(dash_direction_step);
        dash_direction_step = glms_vec3_scale(dash_direction_step, gameclocks.deltatime * 15.f);
        archetype_dynamic->game_component.positions.data[EntityHero] = glms_vec4_add(archetype_dynamic->game_component.positions.data[EntityHero], (vec4s){dash_direction_step.x, dash_direction_step.y, dash_direction_step.z, 0.f});
    }
    if (archetype_dynamic->actionstate.action_states.data[EntityHero] == ActionSpecial) {
        vec3s dash_direction_step = (vec3s){0.f, 0.f, 1.f};
        dash_direction_step = glms_vec3_rotate(dash_direction_step, archetype_dynamic->game_component.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dash_direction_step = glms_vec3_normalize(dash_direction_step);
        dash_direction_step = glms_vec3_scale(dash_direction_step, gameclocks.deltatime * 11.f);
        archetype_dynamic->game_component.positions.data[EntityHero] = glms_vec4_add(archetype_dynamic->game_component.positions.data[EntityHero], (vec4s){dash_direction_step.x, dash_direction_step.y, dash_direction_step.z, 0.f});
    }
    // archetype_dynamic->game_component.rotations.data[EntityHero].y;
    logTimingStart();
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        sops_animator_update_animation(&memory->permanent, &archetype_dynamic->actionstate.animators.data[i], &ModelSkinDataArray[archetype_dynamic->gfx_skin_component.skinnedmeshid.data[i]].meshes.data[0], gameclocks.deltatime);
    }
    logTimingEnd(gamelog, "sops_animator_update_animation");

    // for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
    //     archetype_static->game_component.velocities.data[i] = glms_vec3_normalize(archetype_static->game_component.velocities.data[i]);
    //     archetype_static->game_component.velocities.data[i] = glms_vec3_scale(archetype_static->game_component.velocities.data[i], archetype_static->game_component.speeds.data[i] * gameclocks.deltatime);
    //     archetype_static->game_component.positions.data[i] = glms_vec3_add(archetype_static->game_component.positions.data[i], archetype_static->game_component.velocities.data[i]);
    // }

    // $collisions
    //---------------------------------------------------------------------------------------------------
    const i32 max_pass_count = 3;
    for (i32 pass = 0; pass < max_pass_count; ++pass) {
        for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
            for (i32 j = 0; j < archetype_static->entity_data.entity_length; ++j) {
                phops_collide(&archetype_dynamic->game_component, i, &archetype_static->game_component, j);
            }
        }
    }

#define BRUTEFORCE
#ifdef BRUTEFORCE
    logTimingStart();
    for (i32 pass = 0; pass < max_pass_count; ++pass) {
        for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
            for (i32 j = 0; j < archetype_dynamic->entity_data.entity_length; ++j) {
                phops_collideCirclesSystem(&archetype_dynamic->game_component, i, &archetype_dynamic->game_component, j);
            }
        }
    }
    logTimingEnd(gamelog, "brute force collisions");
#endif

// #define OPTIMIZED
#ifdef OPTIMIZED
    // static f32 gridtimer = 0.f;
    // static f32 maxtiming = 10.f;
    // static bool isinitialized = false;
    // if (isinitialized == false) {
    //     gridUpdateEntities(archetype_dynamic, gridcellsize);
    //     isinitialized = true;
    // }
    // log("grid timer = %f", gridtimer);
    // if (gridtimer == 0.f) {
    //     gridUpdateEntities(archetype_dynamic, gridcellsize);
    // }

    logTimingStart();
    gridUpdateEntities(archetype_dynamic, gridcellsize);
    MapIterator_Array_i32 griditerator = MapIterator_Array_i32_create(grid);
    while (MapIterator_Array_i32_next(&griditerator)) {
        for (i32 pass = 0; pass < max_pass_count; ++pass) {
            for (i32 i = 0; i < griditerator.val.length; ++i) {
                for (i32 j = 0; j < griditerator.val.length; ++j) {
                    // printf("iter'd hash result = %llu\n", griditerator.val.length);
                    collideCirclesSystem(&archetype_dynamic->game_component, i, &archetype_dynamic->game_component, j);
                }
            }
        }
    }
    // log("grid length = %llu", grid->length);
    gridUpdateEntitiesDestroy();
    logTimingEnd(gamelog, "grid partition collisions");

    // if (gridtimer >= maxtiming) {
    //     gridUpdateEntitiesDestroy();
    //     gridtimer = 0.f;
    // }
    // if (gridtimer < maxtiming) {
    //     gridtimer += gameclocks.deltatime;
    // }
#endif

    // $camera
    //---------------------------------------------------------------------------------------------------
    proj = glms_perspective(glm_rad(20.f), cast(f32, gameviewport.width) / cast(f32, gameviewport.height), 0.1f, 100.f);
    // proj = glms_ortho(0.f, cast(f32, gameviewport.width), 0.f, cast(f32, gameviewport.height), 0.1f, 100.f);
    view = glms_mat4_identity();
    mat4s camera_model = glms_mat4_identity();
    view = glms_translate(view, (vec3s){0.f, 0.f, -25.f});
    view = glms_rotate(view, glm_rad(45.f), (vec3s){1.f, 0.f, 0.f});
    view = glms_rotate(view, glm_rad(-45.f), (vec3s){0.f, 1.f, 0.f});
    view = glms_rotate(view, glm_rad(0.f), (vec3s){0.f, 0.f, 1.f});
    vec4s invpos = glms_vec4_scale(archetype_dynamic->game_component.positions.data[EntityHero], -1.f);
    camera_model = glms_translate(camera_model, (vec3s){invpos.x, invpos.y, invpos.z});
    view = glms_mat4_mul(view, camera_model);
    glms_frustum_planes(glms_mat4_mul(proj, view), frustum_planes);
    mat4s inv_view = glms_mat4_inv(view);
    cam_pos = (vec4s){inv_view.col[3].x, inv_view.col[3].y, inv_view.col[3].z};

    // $gui
    //---------------------------------------------------------------------------------------------------
    guiview = glms_mat4_identity();
    guiproj = glms_ortho(0.f, cast(f32, gameviewport.width), 0.f, cast(f32, gameviewport.height), 0.1f, 100.f);
    guiview = glms_translate(guiview, (vec3s){cast(f32, gameviewport.width) * .5f, cast(f32, gameviewport.height) * .5f, -.1f});
    for (i32 i = 0; i < 1; ++i) {
        // vec4s enemypos = archetype_dynamic->game_component.positions.data[1];
        //---------------------------------------------------------------------------------------------------
        guimodel = glms_mat4_identity();
        // guimodel = glms_translate(guimodel, (vec4s){-.8f, -.8f, 0.f});
        guimodel = glms_translate(guimodel, (vec3s){0.f, 0.f, 0.f});
        guimodel = glms_rotate_x(guimodel, 0.f);
        guimodel = glms_rotate_y(guimodel, 0.f);
        guimodel = glms_rotate_z(guimodel, 0.f);
        guimodel = glms_scale(guimodel, (vec3s){10.f, 10.f, 10.f});
        // f32 hpscale = (archetype_dynamic->attribstate.health.data[EntityHero] / 1000.f) * .1f;
        // guimodel = glms_scale(guimodel, (vec4s){hpscale, .05f, 1.f});
        // guimodel = glms_scale(guimodel, (vec4s){gameviewport.width * .5f, 10.f, 10.f});
    }

    // $mouse deprojection
    //---------------------------------------------------------------------------------------------------
    // printf("rot = %f\n", rot);
    // game_component->models.data[EntityHero] = glms_translate(game_component->models.data[EntityHero], (vec4s){((f32)input->MousePos.x / (1024.f / 4.f)) - 2.f, (((f32)input->MousePos.y / (576.f / 4.f)) * -1.f) + 2.f, 0.f});
    // game_component->models.data[EntityHero] = glms_translate(game_component->models.data[EntityHero], game_component->positions.data[EntityHero]);
    // game_component->models.data[EntityHero] = glms_rotate(game_component->models.data[EntityHero], glm_rad(rot), (vec4s){1.f, 0.f, 1.f});
    static_local bool s = true;
    // printf("%d\n", input->MouseButtons[0].EndedDown);
    if (input->MouseButtons[0].EndedDown) { s = false; } else { s = true; }
    // glUniform1f(glGetUniformLocation(game_component->shaders.data[EntityHero], "scl"), s);
    // // glUniform3f(glGetUniformLocation(game_component->shaders.data[EntityHero], "inputPos"), input->MousePos.x, 0.f, 0.f);
    // // glUniform3f(glGetUniformLocation(game_component->shaders.data[EntityHero], "inputPos"), 0.f, 0.f, 0.f);

    // $models
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        archetype_dynamic->gfx_skin_component.models.data[i] = glms_mat4_identity();
        vec4s position = archetype_dynamic->game_component.positions.data[i];
        archetype_dynamic->gfx_skin_component.models.data[i] = glms_translate(archetype_dynamic->gfx_skin_component.models.data[i], (vec3s){position.x, position.y, position.z});
        archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_x(archetype_dynamic->gfx_skin_component.models.data[i], archetype_dynamic->game_component.rotations.data[i].x);
        archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_y(archetype_dynamic->gfx_skin_component.models.data[i], archetype_dynamic->game_component.rotations.data[i].y);
        archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_z(archetype_dynamic->gfx_skin_component.models.data[i], archetype_dynamic->game_component.rotations.data[i].z);
        // archetype_dynamic->gfx_skin_component.models.data[i] = glms_scale(archetype_dynamic->gfx_skin_component.models.data[i], archetype_dynamic->game_component.scales.data[i]);
        archetype_dynamic->gfx_skin_component.models.data[i] = glms_scale(archetype_dynamic->gfx_skin_component.models.data[i], (vec3s){.01f, .01f, .01f});
    }
    for (i32 i = 0; i < archetype_guibars->entity_data.entity_length; ++i) {
        vec4s position = archetype_dynamic->game_component.positions.data[i];
        position.y += 2.f;
        const f32 gui_scale_x = 0.45f;
        const f32 gui_scale_y = 0.025f;
        archetype_guibars->guibarsstate.models.data[i] = glms_mat4_identity();
        archetype_guibars->guibarsstate.models.data[i] = glms_translate(archetype_guibars->guibarsstate.models.data[i], (vec3s){position.x, position.y, position.z});
        archetype_guibars->guibarsstate.models.data[i] = glms_rotate_z(archetype_guibars->guibarsstate.models.data[i], glm_rad(0.f));
        archetype_guibars->guibarsstate.models.data[i] = glms_rotate_y(archetype_guibars->guibarsstate.models.data[i], glm_rad(45.f));
        archetype_guibars->guibarsstate.models.data[i] = glms_rotate_x(archetype_guibars->guibarsstate.models.data[i], glm_rad(-45.f));
        archetype_guibars->guibarsstate.models.data[i] = glms_scale(archetype_guibars->guibarsstate.models.data[i], (vec3s){gui_scale_x, gui_scale_y, 1.f});
    }
    for (i32 i = 0; i < archetype_guibuttons->entity_data.entity_length; ++i) {
        // vec4s position = archetype_dynamic->game_component.positions.data[i];
        // vec4s position = (vec4s){0.f};
        vec4s position = archetype_dynamic->game_component.positions.data[0];
        const f32 gui_scale_x = 0.5f;
        const f32 gui_scale_y = 0.5f;
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_mat4_identity();
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[i], (vec3s){position.x, position.y, position.z});
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_rotate_z(archetype_guibuttons->gui_buttons_state.models.data[i], glm_rad(0.f));
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_rotate_y(archetype_guibuttons->gui_buttons_state.models.data[i], glm_rad(45.f));
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_rotate_x(archetype_guibuttons->gui_buttons_state.models.data[i], glm_rad(-45.f));
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_scale(archetype_guibuttons->gui_buttons_state.models.data[i], (vec3s){gui_scale_x, gui_scale_y, 1.f});
    }
    for (i32 i = 0; i < archetype_guibuttons->entity_data.entity_length; ++i) {
        f32 movement = -10.f;
        f32 increment = (f32)i * 3.f;
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[i], (vec3s){movement + increment, -7.f, 0.f});
    }
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonTrait] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonTrait], (vec4s){-6.5f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonAttack] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonAttack], (vec4s){-4.0f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonPower] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonPower], (vec4s){-1.5f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonSpecial] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonSpecial], (vec4s){1.5f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonDefense] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonDefense], (vec4s){4.f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonUltimate] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonUltimate], (vec4s){6.5f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonDash] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonDash], (vec4s){-8.5f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonInteract] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonInteract], (vec4s){-10.5f, -8.f, 0.f});
    for (i32 i = 0; i < archetype_sprite->entity_data.entity_length; ++i) {
        vec4s position = archetype_dynamic->game_component.positions.data[0];
        archetype_sprite->models.data[i] = glms_mat4_identity();
        archetype_sprite->models.data[i] = glms_translate(archetype_sprite->models.data[i], (vec3s){position.x, position.y, position.z});
        archetype_sprite->models.data[i] = glms_rotate_z(archetype_sprite->models.data[i], glm_rad(0.f));
        archetype_sprite->models.data[i] = glms_rotate_y(archetype_sprite->models.data[i], glm_rad(0.f));
        archetype_sprite->models.data[i] = glms_rotate_x(archetype_sprite->models.data[i], glm_rad(-90.f));
        f32 const sprite_scale = 3.f;
        archetype_sprite->models.data[i] = glms_scale(archetype_sprite->models.data[i], (vec3s){sprite_scale, sprite_scale, sprite_scale});
    }
    for (i32 i = 0; i < archetype_slash->entity_data.entity_border; ++i) {
        vec4s position = archetype_dynamic->game_component.positions.data[i];
        vec4s rot = archetype_dynamic->game_component.rotations.data[i];
        archetype_slash->models.data[i] = glms_mat4_identity();
        archetype_slash->models.data[i] = glms_translate(archetype_slash->models.data[i], (vec3s){position.x, position.y, position.z});
        // note(ibrahim): rotations are stored in radians
        archetype_slash->models.data[i] = glms_rotate_z(archetype_slash->models.data[i], rot.z);
        archetype_slash->models.data[i] = glms_rotate_y(archetype_slash->models.data[i], rot.y);
        archetype_slash->models.data[i] = glms_rotate_x(archetype_slash->models.data[i], rot.x);
        // log(gamelog, "{%f, %f, %f}", rot.x, rot.y, rot.z);
        archetype_slash->models.data[i] = glms_scale(archetype_slash->models.data[i], (vec3s){1.f, 1.f, 1.f});
    }
#ifdef DEBUGRENDER
    for (i32 i = 0; i < 1; ++i) {
        tmodel = glms_mat4_identity();
        tmodel = glms_translate(tmodel, archetype_dynamic->game_component.positions.data[EntityHero]);
        tmodel = glms_rotate_x(tmodel, archetype_dynamic->game_component.rotations.data[EntityHero].x);
        tmodel = glms_rotate_y(tmodel, archetype_dynamic->game_component.rotations.data[EntityHero].y);
        tmodel = glms_rotate_z(tmodel, archetype_dynamic->game_component.rotations.data[EntityHero].z);
        tmodel = glms_scale(tmodel, (vec4s){1.f, 1.f, 1.f});
    }
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        archetype_dynamic->dbgstate.models.data[i] = glms_mat4_identity();
        archetype_dynamic->dbgstate.models.data[i] = glms_translate(archetype_dynamic->dbgstate.models.data[i], archetype_dynamic->game_component.positions.data[i]);
        archetype_dynamic->dbgstate.models.data[i] = glms_rotate_x(archetype_dynamic->dbgstate.models.data[i], archetype_dynamic->game_component.rotations.data[i].x);
        archetype_dynamic->dbgstate.models.data[i] = glms_rotate_y(archetype_dynamic->dbgstate.models.data[i], archetype_dynamic->game_component.rotations.data[i].y);
        archetype_dynamic->dbgstate.models.data[i] = glms_rotate_z(archetype_dynamic->dbgstate.models.data[i], archetype_dynamic->game_component.rotations.data[i].z);
        archetype_dynamic->dbgstate.models.data[i] = glms_scale(archetype_dynamic->dbgstate.models.data[i], archetype_dynamic->game_component.scales.data[i]);
    }
#endif
    // for (i32 i = 0; i < 1; ++i) {
    //     archetype_dynamic->gfx_skin_component.models.data[i] = glms_mat4_identity();
    //     archetype_dynamic->gfx_skin_component.models.data[i] = glms_translate(archetype_dynamic->gfx_skin_component.models.data[i], archetype_dynamic->game_component.positions.data[i]);
    //     archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_x(archetype_dynamic->gfx_skin_component.models.data[i], archetype_dynamic->game_component.rotations.data[i].x);
    //     archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_y(archetype_dynamic->gfx_skin_component.models.data[i], archetype_dynamic->game_component.rotations.data[i].y);
    //     archetype_dynamic->gfx_skin_component.models.data[i] = glms_rotate_z(archetype_dynamic->gfx_skin_component.models.data[i], archetype_dynamic->game_component.rotations.data[i].z);
    //     archetype_dynamic->gfx_skin_component.models.data[i] = glms_scale(archetype_dynamic->gfx_skin_component.models.data[i], archetype_dynamic->game_component.scales.data[i]);
    //     archetype_dynamic->dbgstate.models.data[i] = archetype_dynamic->gfx_skin_component.models.data[i];
    // }
    for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
        vec4s position = archetype_static->game_component.positions.data[i];
        vec4s scales = archetype_static->game_component.scales.data[i];
        archetype_static->gfx_component.models.data[i] = glms_mat4_identity();
        archetype_static->gfx_component.models.data[i] = glms_translate(archetype_static->gfx_component.models.data[i], (vec3s){position.x, position.y, position.z});
        archetype_static->gfx_component.models.data[i] = glms_rotate_x(archetype_static->gfx_component.models.data[i], archetype_static->game_component.rotations.data[i].x);
        archetype_static->gfx_component.models.data[i] = glms_rotate_y(archetype_static->gfx_component.models.data[i], archetype_static->game_component.rotations.data[i].y);
        archetype_static->gfx_component.models.data[i] = glms_rotate_z(archetype_static->gfx_component.models.data[i], archetype_static->game_component.rotations.data[i].z);
        archetype_static->gfx_component.models.data[i] = glms_scale(archetype_static->gfx_component.models.data[i], (vec3s){scales.x, scales.y, scales.z});
        archetype_static->dbgstate.models.data[i] = archetype_static->gfx_component.models.data[i];
        // archetype_static->gfx_component.models.data[i] = archetype_static->game_component.models.data[i];
    }
    for (i32 i = 0; i < archetype_ground->entity_data.entity_length; ++i) {
        archetype_ground->gfx_component.models.data[i] = glms_mat4_identity();
        vec4s position = archetype_ground->gfx_component.positions.data[i];
        archetype_ground->gfx_component.models.data[i] = glms_translate(archetype_ground->gfx_component.models.data[i], (vec3s){position.x, position.y, position.z});
        // archetype_ground->gfx_component.models.data[i] = glms_rotate_x(archetype_ground->gfx_component.models.data[i], archetype_ground->gfx_component.rotations.data[i].x);
        // archetype_ground->gfx_component.models.data[i] = glms_rotate_y(archetype_ground->gfx_component.models.data[i], archetype_ground->gfx_component.rotations.data[i].y);
        // archetype_ground->gfx_component.models.data[i] = glms_rotate_z(archetype_ground->gfx_component.models.data[i], archetype_ground->gfx_component.rotations.data[i].z);
        // archetype_ground->gfx_component.models.data[i] = glms_scale(archetype_ground->gfx_component.models.data[i], archetype_ground->gfx_component.scales.data[i]);
        // archetype_ground->dbgstate.models.data[i] = archetype_ground->gfx_component.models.data[i];
        // archetype_ground->gfx_component.models.data[i] = archetype_ground->gfx_component.models.data[i];
    }
    for (i32 i = 0; i < archetype_landscape->entity_data.entity_length; ++i) {
        archetype_landscape->gfx_landscape_component.models.data[i] = glms_mat4_identity();
        vec4s position = archetype_landscape->gfx_landscape_component.positions.data[i];
        archetype_landscape->gfx_landscape_component.models.data[i] = glms_translate(archetype_landscape->gfx_landscape_component.models.data[i], (vec3s){position.x, position.y, position.z});
        // archetype_landscape->gfx_landscape_component.models.data[i] = glms_rotate_x(archetype_landscape->gfx_landscape_component.models.data[i], archetype_landscape->gfx_landscape_component.rotations.data[i].x);
        // archetype_landscape->gfx_landscape_component.models.data[i] = glms_rotate_y(archetype_landscape->gfx_landscape_component.models.data[i], archetype_landscape->gfx_landscape_component.rotations.data[i].y);
        // archetype_landscape->gfx_landscape_component.models.data[i] = glms_rotate_z(archetype_landscape->gfx_landscape_component.models.data[i], archetype_landscape->gfx_landscape_component.rotations.data[i].z);
        // archetype_landscape->gfx_landscape_component.models.data[i] = glms_scale(archetype_landscape->gfx_landscape_component.models.data[i], archetype_landscape->gfx_landscape_component.scales.data[i]);
        // archetype_landscape->dbgstate.models.data[i] = archetype_landscape->gfx_landscape_component.models.data[i];
        // archetype_landscape->gfx_landscape_component.models.data[i] = archetype_landscape->gfx_landscape_component.models.data[i];
    }
    for (i32 i = 0; i < archetype_light->entity_data.entity_length; ++i) {
        archetype_light->gfx_component.models.data[i] = glms_mat4_identity();
        vec4s position = archetype_static->game_component.positions.data[i];
        vec4s scales = archetype_static->game_component.scales.data[i];
        // log("light archetype position = %f, %f, %f", archetype_light->gfx_component.positions.data[i].x, archetype_light->gfx_component.positions.data[i].y, archetype_light->gfx_component.positions.data[i].z);
        archetype_light->gfx_component.models.data[i] = glms_translate(archetype_light->gfx_component.models.data[i], (vec3s){position.x, position.y, position.z});
        archetype_light->gfx_component.models.data[i] = glms_rotate_x(archetype_light->gfx_component.models.data[i], archetype_light->gfx_component.rotations.data[i].x);
        archetype_light->gfx_component.models.data[i] = glms_rotate_x(archetype_light->gfx_component.models.data[i], archetype_light->gfx_component.rotations.data[i].y);
        archetype_light->gfx_component.models.data[i] = glms_rotate_x(archetype_light->gfx_component.models.data[i], archetype_light->gfx_component.rotations.data[i].z);
        archetype_light->gfx_component.models.data[i] = glms_scale(archetype_light->gfx_component.models.data[i], (vec3s){scales.x, scales.y, scales.z});
    }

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
    glViewport(0, 0, gameviewport.width, gameviewport.height);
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

        for (i32 i = 0; i < archetype_ground->entity_data.entity_length; ++i) {
            if(frustum_sphere_test(archetype_ground->gfx_component.positions.data[i], archetype_ground->gfx_component.bounding_radii.data[i], frustum_planes)) {
                Array_i32_append(&memory->transient, &frustum_cull_indices, i);
            }
        }
        // log(gamelog, "frustum_cull_indices.length = %llu", frustum_cull_indices.length);
        // for (i32 i = 0; i < archetype_ground->entity_data.entity_length; ++i) {
        for (i32 i = 0; i < frustum_cull_indices.length; ++i) {
            i32 index = frustum_cull_indices.data[i];
            glUseProgram(archetype_ground->gfx_component.shaders.data[index].id);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, archetype_ground->gfx_component.textures.data[index]);
            glActiveTexture(GL_TEXTURE1);
            // glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_checkerfloor]);
            glBindTexture(GL_TEXTURE_2D, archetype_ground->gfx_component.textures.data[index]);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &archetype_ground->gfx_component.shaders.data[index], "material.ambient"), 0.7f, 0.9f, 1.0f);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &archetype_ground->gfx_component.shaders.data[index], "material.diffuse"), 1.0f, 1.0f, 1.0f);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &archetype_ground->gfx_component.shaders.data[index], "material.specular"), 1.0f, 1.0f, 1.0f);
            glUniform1f(shops_shader_uniform_get(&memory->permanent, &archetype_ground->gfx_component.shaders.data[index], "material.shininess"), 32.0f);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &archetype_ground->gfx_component.shaders.data[index], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
            shops_uniform_mvp_bind(ubo_mvp, archetype_ground->gfx_component.models.data[index], view, proj);
            glBindVertexArray(archetype_ground->gfx_component.vaos.data[index]);
            glDrawElements(GL_TRIANGLES, archetype_ground->gfx_component.idxcounts.data[index], GL_UNSIGNED_INT, 0);
        }
        Array_i32_destroy(arena_temp.arena, &frustum_cull_indices);
    memops_arena_temp_end(arena_temp);
    }

    for (i32 i = 0; i < archetype_landscape->entity_data.entity_length; ++i) {
        glUseProgram(archetype_landscape->gfx_landscape_component.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_landscape->gfx_landscape_component.textures_0.data[i]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, archetype_landscape->gfx_landscape_component.textures_1.data[i]);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, archetype_landscape->gfx_landscape_component.textures_2.data[i]);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, archetype_landscape->gfx_landscape_component.textures_mask.data[i]);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &archetype_landscape->gfx_landscape_component.shaders.data[i], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &archetype_landscape->gfx_landscape_component.shaders.data[i], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &archetype_landscape->gfx_landscape_component.shaders.data[i], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &archetype_landscape->gfx_landscape_component.shaders.data[i], "material.shininess"), 32.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &archetype_landscape->gfx_landscape_component.shaders.data[i], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
        shops_uniform_mvp_bind(ubo_mvp, archetype_landscape->gfx_landscape_component.models.data[i], view, proj);
        // glUniformMatrix4fv(shops_shader_uniform_get(&memory->permanent, &archetype_landscape->gfx_landscape_component.shaders.data[i], "uTiling0"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(archetype_landscape->gfx_landscape_component.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, archetype_landscape->gfx_landscape_component.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    // printf("LANDSCAPE ENTITY COUNT: %d\n", archetype_landscape->entity_data.entity_length);
    // for (i32 i = 0; i < archetype_landscape->entity_data.entity_length; ++i) {
    //     printf("L%d: vao=%u idx=%u tex0=%u tex1=%u tex2=%u mask=%u\n",
    //         i,
    //         archetype_landscape->gfx_component.vaos.data[i],
    //         archetype_landscape->gfx_component.idxcounts.data[i],
    //         archetype_landscape->gfx_component.textures_0.data[i],
    //         archetype_landscape->gfx_component.textures_1.data[i],
    //         archetype_landscape->gfx_component.textures_2.data[i],
    //         archetype_landscape->gfx_component.textures_mask.data[i]
    //     );
    // }

    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        Array_mat4s transforms = archetype_dynamic->actionstate.animators.data[i].final_bone_matrices;
        glUseProgram(archetype_dynamic->gfx_skin_component.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_dynamic->gfx_skin_component.textures.data[i]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, archetype_dynamic->gfx_skin_component.textures.data[i]);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.shininess"), 32.0f);
        glUniform3f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
        static f32 star_shader_time_variable = 0.f;
        star_shader_time_variable += gameclocks.deltatime * .01f;
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], "time"), star_shader_time_variable);
        i32 bone_length = transforms.length;
        if (bone_length > 100) { bone_length = 100; }
        glBindBuffer(GL_UNIFORM_BUFFER, ubo_bones);
        glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(mat4s) * bone_length, transforms.data);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);
        // for (i32 k = 0; k < transforms.length - 1; k++) {
        //     glUniformMatrix4fv(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_skin], (char *)bone_uniforms.data[k].data), 1, GL_FALSE, &transforms.data[k].m00);
        // }
        shops_uniform_mvp_bind(ubo_mvp, archetype_dynamic->gfx_skin_component.models.data[i], view, proj);
        glBindVertexArray(archetype_dynamic->gfx_skin_component.modelskins.data[i].meshes.data[0].vao);
        glDrawElements(GL_TRIANGLES, archetype_dynamic->gfx_skin_component.modelskins.data[i].meshes.data[0].indices.length, GL_UNSIGNED_INT, 0);
    }

    {
    memops_arena_temp arena_temp = memops_arena_temp_begin(&memory->transient);
        Array_i32 frustum_cull_indices;
        frustum_cull_indices = Array_i32_reserve(&memory->transient, 1024);
        for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
            if(frustum_sphere_test(archetype_static->game_component.positions.data[i], archetype_static->gfx_component.bounding_radii.data[i], frustum_planes)) {
                Array_i32_append(&memory->transient, &frustum_cull_indices, i);
            }
        }
        // log(gamelog, "frustum_cull_indices.length = %llu", frustum_cull_indices.length);
        // for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
        for (i32 i = 0; i < frustum_cull_indices.length; ++i) {
            i32 index = frustum_cull_indices.data[i];
            glUseProgram(archetype_static->gfx_component.shaders.data[index].id);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, archetype_static->gfx_component.textures.data[index]);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, archetype_static->gfx_component.textures.data[index]);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &archetype_static->gfx_component.shaders.data[index], "material.ambient"), 0.7f, 0.9f, 1.0f);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &archetype_static->gfx_component.shaders.data[index], "material.diffuse"), 1.0f, 1.0f, 1.0f);
            glUniform3f(shops_shader_uniform_get(&memory->permanent, &archetype_static->gfx_component.shaders.data[index], "material.specular"), 1.0f, 1.0f, 1.0f);
            glUniform1f(shops_shader_uniform_get(&memory->permanent, &archetype_static->gfx_component.shaders.data[index], "material.shininess"), 32.0f);
            shops_uniform_mvp_bind(ubo_mvp, archetype_static->gfx_component.models.data[index], view, proj);
            glBindVertexArray(archetype_static->gfx_component.vaos.data[index]);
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
            glDrawElements(GL_TRIANGLES, archetype_static->gfx_component.idxcounts.data[index], GL_UNSIGNED_INT, 0);
        }
        Array_i32_destroy(arena_temp.arena, &frustum_cull_indices);
    memops_arena_temp_end(arena_temp);
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    for (i32 i = 0; i < archetype_slash->entity_data.entity_border; ++i) {
        // if (archetype_slash->is_active.data[i]) {
            glUseProgram(archetype_slash->shaders.data[i].id);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, archetype_slash->textures.data[i]);
            // log(gamelog, "ranges{%f, %f}", archetype_slash->frame_ranges.data[i].x, archetype_slash->frame_ranges.data[i].y);
            if (i == EntityHero) {
                glUniform4f(shops_shader_uniform_get(&memory->permanent, &archetype_slash->shaders.data[i], "uColor"), 0.0f, 0.4f, 0.8f, 1.0f);
            } else {
                glUniform4f(shops_shader_uniform_get(&memory->permanent, &archetype_slash->shaders.data[i], "uColor"), 0.8f, 0.0f, 0.0f, 0.2f);
            }
            glUniform1f(shops_shader_uniform_get(&memory->permanent, &archetype_slash->shaders.data[i], "uStartTime"), archetype_slash->frame_ranges.data[i].x * gameclocks.fixedtimestep);
            glUniform1f(shops_shader_uniform_get(&memory->permanent, &archetype_slash->shaders.data[i], "uEndTime"), archetype_slash->frame_ranges.data[i].y * gameclocks.fixedtimestep);
            glUniform1f(shops_shader_uniform_get(&memory->permanent, &archetype_slash->shaders.data[i], "uTime"), archetype_slash->frame_elapsed_times.data[i]);
            // log(gamelog, "time elapsed: %f", (f32)gameclocks.timeelapsed);
            archetype_slash->frame_elapsed_times.data[i] += gameclocks.fixedtimestep;
            // archetype_slash->frame_indices.data[i] += 1;
            shops_uniform_mvp_bind(ubo_mvp, archetype_slash->models.data[i], view, proj);
            glBindVertexArray(archetype_slash->vaos.data[i]);
            glDrawElements(GL_TRIANGLES, archetype_slash->idxcounts.data[i], GL_UNSIGNED_INT, 0);
        // }
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glBindVertexArray(0);

    // for (i32 i = 0; i < archetype_light->entity_data.entity_length; ++i) {
    //     glUseProgram(archetype_light->gfx_component.shaders.data[i].id);
    //     glActiveTexture(GL_TEXTURE0);
    //     glBindTexture(GL_TEXTURE_2D, archetype_light->gfx_component.textures.data[i]);
    //     glUniform4f(shops_shader_uniform_get(&memory->permanent, &archetype_light->gfx_component.shaders.data[i], "Color"), 1.0f, 1.0f, 1.0f, 1.0f);
    //     glUniformMatrix4fv(shops_shader_uniform_get(&memory->permanent, &archetype_light->gfx_component.shaders.data[i], "model"), 1, GL_FALSE, &archetype_light->gfx_component.models.data[i].m00);
    //     glUniformMatrix4fv(shops_shader_uniform_get(&memory->permanent, &archetype_light->gfx_component.shaders.data[i], "view"), 1, GL_FALSE, &view.m00);
    //     glUniformMatrix4fv(shops_shader_uniform_get(&memory->permanent, &archetype_light->gfx_component.shaders.data[i], "proj"), 1, GL_FALSE, &proj.m00);
    //     glBindVertexArray(archetype_light->gfx_component.vaos.data[i]);
    //     glDrawElements(GL_TRIANGLES, archetype_light->gfx_component.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    // }

#ifdef DEBUGRENDER
    glDisable(GL_DEPTH_TEST);
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        glUseProgram(archetype_dynamic->dbgstate.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_dynamic->dbgstate.textures.data[i]);
        glUniform4f(shops_shader_uniform_get(&memory->permanent, &archetype_dynamic->dbgstate.shaders.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        // glUniform4f(shops_shader_uniform_get(&memory->permanent, &archetype_dynamic->dbgstate.shaders.data[i], "ColorNonExistent"), 0.0f, 1.0f, 0.0f, 1.0f);
        // ropsCheckError_();
        uniform_mvp_bind(ubo_mvp, archetype_dynamic->dbgstate.models.data[i], view, proj);
        glBindVertexArray(archetype_dynamic->dbgstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, archetype_dynamic->dbgstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
        glUseProgram(archetype_static->dbgstate.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_static->dbgstate.textures.data[i]);
        glUniform4f(shops_shader_uniform_get(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        uniform_mvp_bind(ubo_mvp, archetype_static->dbgstate.models.data[i], view, proj);
        glBindVertexArray(archetype_static->dbgstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, archetype_static->dbgstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < 3; ++i) {
        glUseProgram(archetype_static->dbgstate.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_static->dbgstate.textures.data[i]);
        glUniform4f(shops_shader_uniform_get(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "Color"), 1.0f, 0.0f, 1.0f, 1.0f);
        uniform_mvp_bind(ubo_mvp, tptsmodl[i], view, proj);
        glBindVertexArray(MeshDataArray[resource_mesh_box].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_box].indices_count, GL_UNSIGNED_INT, 0);
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);  
    for (i32 i = 0; i < 1; ++i) {
        glUseProgram(ShaderDataArray[resource_shader_unlit].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        glUniform4f(shops_shader_uniform_get(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "Color"), 1.0f, 0.0f, 1.0f, 0.3f);
        uniform_mvp_bind(ubo_mvp, tmodel, view, proj);
        glBindVertexArray(MeshDataArray[resource_mesh_triangle].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_triangle].indices_count, GL_UNSIGNED_INT, 0);
    }
    glDisable(GL_BLEND);
#endif

#ifdef MRT
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(ShaderDataArray[resource_shader_fs_triangle].id);

    // Bind textures
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, game_framebuffer_payload->color_tex);
    glUniform1i(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uColor"), 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, game_framebuffer_payload->normal_tex);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glUniform1i(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uNormal"), 1);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, game_framebuffer_payload->depth_tex);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
    glUniform1i(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uDepth"), 2);

    // Common uniforms
    glUniform2f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uInvTexSize"), 1.f/(float)gameviewport.height, 1.f/(float)gameviewport.width);

    glUniform1f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uNear"), .1f);
    glUniform1f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uFar"),  100.f);

    // Edge tuning (reasonable defaults)
    glUniform1i(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uDebug"), 0);
    glUniform1f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uStrength"), 1.0f);
    glUniform1f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uKernelScale"), 0.5f);
    glUniform1f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uThresholdLo"), 0.035f);
    glUniform1f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uThresholdHi"), 0.05f);
    glUniform1f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uNormalDotEps"), .05f);
    glUniform1f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uDepthEps"), .002f);
    glUniform1f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uLumaWeight"), 0.05f);
    glUniform1f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uNormalWeight"), 1.0f);
    glUniform1f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uDepthWeight"), 1.3f);
    glUniform3f(glGetUniformLocation(ShaderDataArray[resource_shader_fs_triangle].id, "uOutlineColor"), 0.0f, 0.0f, 0.0f);

    glBindVertexArray(game_framebuffer_payload->fsVAO);
    glDrawArrays(GL_TRIANGLES, 0, 3);
#endif

    glDisable(GL_DEPTH_TEST);
    for (i32 entity_index = 0; entity_index < archetype_guibars->entity_data.entity_length; ++entity_index) {
        glUseProgram(ShaderDataArray[resource_shader_gui].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        if (entity_index == 0) {
            glUniform4f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_gui], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        } else {
            glUniform4f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_gui], "Color"), 1.0f, 0.0f, 0.0f, 1.0f);
        }
        f32 hpscale = archetype_dynamic->attribstate.health.data[entity_index] / archetype_dynamic->attribstate.maxhealth.data[entity_index];
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_gui], "normalized_health"), hpscale);
        shops_uniform_mvp_bind(ubo_mvp, archetype_guibars->guibarsstate.models.data[entity_index], view, proj);
        glBindVertexArray(MeshDataArray[resource_mesh_sprite].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_sprite].indices_count, GL_UNSIGNED_INT, 0);
    }

    gops_archetype_gui_buttons_copy_data_to_gpu(archetype_dynamic, gpubuffer_buttons_state, ButtonCount);
    for (i32 i = 0; i < ButtonCount; ++i) {
        glUseProgram(ShaderDataArray[resource_shader_action].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_guibuttons->gui_buttons_state.textures.data[i]);
        glUniform4f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_action], "Color"), 1.0f, 1.0f, 1.0f, 1.0f);
        glUniform1f(shops_shader_uniform_get(&memory->permanent, &ShaderDataArray[resource_shader_action], "normalized_value"), gpubuffer_buttons_state[i] / gpubuffer_buttons_max_state[i]);
        shops_uniform_mvp_bind(ubo_mvp, archetype_guibuttons->gui_buttons_state.models.data[i], view, proj);
        glBindVertexArray(MeshDataArray[resource_mesh_sprite].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_sprite].indices_count, GL_UNSIGNED_INT, 0);
    }
    glEnable(GL_DEPTH_TEST);

    return;
}
