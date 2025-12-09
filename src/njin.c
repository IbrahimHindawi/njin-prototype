#include "njin.h"

#include "Array_string8.h"
#include "gamestate.h"
#include "saha.h"
#include "sops.h"
#include "shops.h"
#include "string8.h"
#include "string8slice.h"
#include "strops.h"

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
MeshData MeshDataArray[resource_mesh_count];

enum ResourceMeshSkinId {
    resource_meshskin_g,
    resource_meshskin_goat,
    resource_meshskin_d,
    resource_meshskin_count,
};
ModelSkin ModelSkinDataArray[resource_meshskin_count];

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
Animation AnimationDataArray[resource_anim_count];

//---------------------------------------------------------------------------------------------------
// entity
//---------------------------------------------------------------------------------------------------
i32 EntityHero = 0;

#define lights_max_count 4
i32 EntityLights[lights_max_count];

Action last_stimulus = ActionNone;
f32 down_time = 0.f;

//---------------------------------------------------------------------------------------------------
// $globals
//---------------------------------------------------------------------------------------------------
vec2s const slash_timing = {7.f, 40.f};
vec2s const slashf_timing = {13.f, 38.f};
vec2s const slashp_timing = {22.f, 60.f};
vec2s const slasht_timing = {0.f, 60.f};
vec2s const slashu_timing = {15.f, 75.f};
vec3s cam_pos;

void setupAttackEffect(SlashArchetype const *archetype_slash, i32 const index, ResourceMeshId const resource_mesh_id, ResourceShaderId const resource_shader_id, ResourceTextureId const resource_texture_id, vec2s const frame_ranges) {
    archetype_slash->vaos.data[index] = MeshDataArray[resource_mesh_id].vao;
    archetype_slash->idxcounts.data[index] = MeshDataArray[resource_mesh_id].indices_count;
    archetype_slash->shaders.data[index] = ShaderDataArray[resource_shader_id];
    archetype_slash->textures.data[index] = TexDataArray[resource_texture_id];
    archetype_slash->models.data[index] = glms_mat4_identity();
    // archetype_slash->is_active.data[index] = true;
    archetype_slash->frame_ranges.data[index] = frame_ranges;
}

// archetypes
static_global StaticArchetype *archetype_static = NULL;
static_global LandscapeArchetype *archetype_landscape = NULL;
static_global GroundArchetype *archetype_ground = NULL;
static_global LightArchetype *archetype_light = NULL;
static_global DynamicArchetype *archetype_dynamic = NULL;
static_global GuiBarsArchetype *archetype_guibars = NULL;
static_global GuiButtonsArchetype *archetype_guibuttons = NULL;
static_global SpriteArchetype *archetype_sprite = NULL;
static_global SlashArchetype *archetype_slash = NULL;

// MVP perspective matrices
mat4s view;
mat4s proj;
vec4s frustum_planes[6];

#define uniform_mvp_binding 0
typedef struct uniform_mvp uniform_mvp;
struct uniform_mvp {
    mat4s model;
    mat4s view;
    mat4s proj;
};

// MVP orthographic matrices
mat4s guiview;
mat4s guiproj;
mat4s guimodel;

// lightdata
u32 light_vao;
vec3s light_sun;
vec3s light_sun_amb;
vec3s light_sun_dif;
vec3s light_sun_spc;
vec3s backgroundcolor;

vec3s light_pt_pos0;
vec3s light_pt_pos1;
vec3s light_pt_pos2;
vec3s light_pt_pos3;

// models
Model *importedmodel;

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
Triangle3 visibilitytriangle3;
Triangle4 visibilitytriangle4;

//---------------------------------------------------------------------------------------------------
// gameplay
//---------------------------------------------------------------------------------------------------
vec3s archetype_dynamic_initial_positions[1024];

// void gameStateSetAngleToVelocity(GameState *gamestate, i32 entity) {
//     vec3s vel = (vec3s){ gamestate->velocities.data[entity].x, 0.f, gamestate->velocities.data[entity].z};
//     vel = glms_vec3_normalize(vel);
//     vec3s b = (vec3s){ 0.f, 0.f, 1.f }; // reference vector to extract angle
//     if (glms_vec3_norm(vel)) {
//         gamestate->rotations.data[entity].y = glms_vec3_angle(vel, b);
//         if (vel.x < 0.f) {
//             b = glms_vec3_scale(b, -1.f);
//             gamestate->rotations.data[entity].y = glms_vec3_angle(vel, b);
//             gamestate->rotations.data[entity].y += Pi;
//         }
//     }
// }

void gameStateSetAngleToVelocity(GameState *gamestate, i32 entity) {
    vec3s vel = (vec3s){ gamestate->velocities.data[entity].x, 0.f, gamestate->velocities.data[entity].z};
    if (glms_vec3_norm(vel)) {
        gamestate->rotations.data[entity].y = atan2f(vel.x, vel.z);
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
void gridUpdateEntities(Arena *arena, DynamicArchetype *archetype_dynamic, f32 cellsize) {
    grid = Map_Array_i32_create(arena);
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; i++) {
        vec3s pos = archetype_dynamic->gamestate.positions.data[i];
        // printf("cell[%d] = {%f, %f}\n", i, pos.x, pos.z);
        ivec3s cell = { floor(pos.x / cellsize), 0.f, floor(pos.z / cellsize) };
        gridkeybuffer[0] = (char)floor(pos.x/cellsize);
        gridkeybuffer[1] = (char)floor(pos.z/cellsize);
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
        // arenaSetPos();
        Array_i32_append(arena, cellcontainer, i);
        gridkeybuffer[0] = 0;
        gridkeybuffer[1] = 0;
        gridkeybuffer[2] = 0;
    }
}

void gridPopulateKeys(Arena *arena) {
    grid = Map_Array_i32_create(arena);
    i32 const numberofcells = 32;
    i32 const halfcount = numberofcells / 2;
    i32 const cellscale = 10;
    for (i32 i = -halfcount; i < halfcount; i++) {
        for (i32 j = -halfcount; j < halfcount; j++) {
            ivec3s cell = { i * cellscale, 0, j * cellscale};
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

void gridUpdateEntitiesDestroy(Arena *arena) {
    // seems like the iterator doesnt mutate the original data
    // which forces us to nuke the hashmap. custom allocator would be great!
    MapIterator_Array_i32 iter = MapIterator_Array_i32_create(arena, grid);
    while (MapIterator_Array_i32_next(arena, &iter)) {
        Array_i32_destroy(arena, &iter.val);
    }
    Map_Array_i32_destroy(arena, grid);
}


void damageApply(AttribState *attribstate, i32 instigatorid, i32 receiverid) {
    attribstate->health.data[receiverid] -= attribstate->damage.data[instigatorid];
    attribstate->health.data[receiverid] = glm_clamp(attribstate->health.data[receiverid], 0.f, attribstate->maxhealth.data[receiverid]);
}

void damageApplyPierce(Arena *arena, DynamicArchetype *archetype_dynamic) {
    // printf("execute: damageApplyPierce\n");
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        for (i32 j = 0; j < archetype_dynamic->entity_data.entity_length; ++j) {
            if (i != j) {
                // log("{%d, %d}, isfacing: %d", i, j, isFacing(&archetype_dynamic->gamestate, i, j, 3.f));
                //  && archetype_dynamic->actionstate.animationtime.data[i] < archetype_dynamic->actionstate.actionreset.data[i] + 0.1f
                // if (archetype_dynamic->actionstate.actionactuated.data[i] == false) { }
                // printf("isfacing: %d\n", isFacing(&archetype_dynamic->gamestate, i, j, 3.f));
                // printf("actiontime >= actionreset: %d\n", archetype_dynamic->actionstate.actiontime.data[i] >= archetype_dynamic->actionstate.actionreset.data[i]);
                // printf("actionactuated: %d\n", archetype_dynamic->actionstate.actionactuated.data[i] == false);
                if (isFacing(&archetype_dynamic->gamestate, i, j, 3.f) && 
                    archetype_dynamic->actionstate.actiontime.data[i] >= archetype_dynamic->actionstate.actionreset.data[i] && 
                    archetype_dynamic->actionstate.actionactuated.data[i] == false) {
                        archetype_dynamic->actionstate.actionactuated.data[i] = true;
                        // do damage
                        damageApply(&archetype_dynamic->attribstate, i, j);
                        // archetype_dynamic->attribstate.health.data[j] -= archetype_dynamic->attribstate.damage.data[i];
                        // archetype_dynamic->attribstate.health.data[j] = glm_clamp(archetype_dynamic->attribstate.health.data[j], 0.f, archetype_dynamic->attribstate.maxhealth.data[j]);
                }
            }
        }
    }
}

void damageApplyCleaved(Arena *arena, DynamicArchetype *archetype_dynamic, i32 entityid) {
    // printf("execute: damageApplyCleaved\n");
    // log("entityheropos = {%f, %f, %f}", archetype_dynamic->gamestate.positions.data[entityid].x, archetype_dynamic->gamestate.positions.data[entityid].y, archetype_dynamic->gamestate.positions.data[entityid].z); 
    // log("tpos0 = {%f, %f, %f}", visibilitytriangle4.p0.x, visibilitytriangle4.p0.y, visibilitytriangle4.p0.z);
    // log("tpos1 = {%f, %f, %f}", visibilitytriangle4.p1.x, visibilitytriangle4.p1.y, visibilitytriangle4.p1.z);
    // log("tpos2 = {%f, %f, %f}", visibilitytriangle4.p2.x, visibilitytriangle4.p2.y, visibilitytriangle4.p2.z);
    // NOTE: Arena sub_arena = arenaFrame(&current_arena)
    void *pos = arenaGetPos(arena);
    visibilitytriangle4 = buildVisibilityTriangle4FromTriangle3(visibilitytriangle3); // object space
    tmodel = glms_mat4_identity();
    tmodel = glms_translate(tmodel, archetype_dynamic->gamestate.positions.data[entityid]);
    tmodel = glms_rotate_x(tmodel, archetype_dynamic->gamestate.rotations.data[entityid].x);
    tmodel = glms_rotate_y(tmodel, archetype_dynamic->gamestate.rotations.data[entityid].y);
    tmodel = glms_rotate_z(tmodel, archetype_dynamic->gamestate.rotations.data[entityid].z);
    tmodel = glms_scale(tmodel, (vec3s){1.f, 1.f, 1.f});
    visibilitytriangle4.p0 = glms_mat4_mulv(tmodel, visibilitytriangle4.p0);
    visibilitytriangle4.p1 = glms_mat4_mulv(tmodel, visibilitytriangle4.p1);
    visibilitytriangle4.p2 = glms_mat4_mulv(tmodel, visibilitytriangle4.p2);
    Array_i32 entitiestodamage = {0};
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        if (i != entityid) {
            if (isInsideTriangle(&archetype_dynamic->gamestate, entityid, i, visibilitytriangle4)) {
                Array_i32_append(arena, &entitiestodamage, i);
            }
        }
    }
    // log("entitiestodamage.length = %llu", entitiestodamage.length);
    if ((archetype_dynamic->actionstate.actiontime.data[entityid] >= archetype_dynamic->actionstate.actionreset.data[entityid]) && 
        archetype_dynamic->actionstate.actionactuated.data[entityid] == false) {
        archetype_dynamic->actionstate.actionactuated.data[entityid] = true;
        if (entitiestodamage.length > 0) {
            for (i32 i = 0; i < entitiestodamage.length; ++i) {
                damageApply(&archetype_dynamic->attribstate, entityid, entitiestodamage.data[i]);
            }
        }
    }
    Array_i32_destroy(arena, &entitiestodamage);
    arenaSetPos(arena, pos);
}

void damageApplyRadial(Arena *arena, DynamicArchetype *archetype_dynamic, i32 entityid) {
    void *pos = arenaGetPos(arena);
    // printf("execute: damageApplyRadial\n");
    Array_i32 entitiestodamage = {0};
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        if (i != entityid) {
            if (isInsideRadius(&archetype_dynamic->gamestate, entityid, i, 3.f)) {
                Array_i32_append(arena, &entitiestodamage, i);
            }
        }
    }
    // log("entitiestodamage.length = %llu", entitiestodamage.length);
    if (entitiestodamage.length > 0) {
        if (archetype_dynamic->actionstate.actiontime.data[entityid] >= archetype_dynamic->actionstate.actionreset.data[entityid] && 
            archetype_dynamic->actionstate.actionactuated.data[entityid] == false) {
            archetype_dynamic->actionstate.actionactuated.data[entityid] = true;
            for (i32 i = 0; i < entitiestodamage.length; ++i) {
                i32 entityidtodamage = entitiestodamage.data[i];
                damageApply(&archetype_dynamic->attribstate, entityid, entityidtodamage);
            }
        }
    }
    Array_i32_destroy(arena, &entitiestodamage);
    arenaSetPos(arena, pos);
}
// action could come from stimulus or from `action` variable
// action here gets reset to zero
void damageProcessType(Arena *arena, DynamicArchetype *archetype_dynamic, i32 entityid, Action action) {
    switch (archetype_dynamic->actionstate.actionstatepayloads.data[entityid].actionstatefragments.data[action].damagetype) {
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
            // printf("default: %d\n", archetype_dynamic->actionstate.actionstatepayloads.data[entityid].actionstatefragments.data[action].damagetype);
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

void gamestate_static_allocate(Arena *arena) {
    printTimingStart();

    void *pos = arenaGetPos(arena);

    // Read file into arena
    string8 text = string8_read_file(arena, level_name);
    Array_string8slice lines = string8slice_split_from_string8(arena, text, '\n');

    i32 archetype_static_alloc_max_capacity = 0;
    i32 archetype_ground_alloc_max_capacity = 0;
    i32 archetype_landscape_alloc_max_capacity = 0;

    for (i32 i = 0; i < lines.length; i++) {
        // Split "name,x,y,z"
        Array_string8slice chunk = string8slice_split(arena, lines.data[i], ',');

        // Temporary convert first chunk to cstr to check type
        void *temp = arenaGetPos(arena);
        char *name = string8slice_to_cstr_temp(arena, chunk.data[0]);

        if (strcmp(name, "ground") == 0 || strcmp(name, "column") == 0) {
            archetype_ground_alloc_max_capacity += 1;
        } else if (strcmp(name, "angel") == 0 || strcmp(name, "wall")  == 0) {
            archetype_static_alloc_max_capacity += 1;
        } else if (strcmp(name, "landscape") == 0) {
            archetype_landscape_alloc_max_capacity += 1;
        } else {
            printf("njin::levelparse::unknown type found\n");
        }

        arenaSetPos(arena, temp);
    }

    arenaSetPos(arena, pos);

    // Allocate archetypes using exact required capacities
    archetype_static = staticArchetypeAlloc(arena, archetype_static_alloc_max_capacity);
    archetype_ground = groundArchetypeAlloc(arena, archetype_ground_alloc_max_capacity);
    archetype_light  = lightArchetypeAlloc(arena, 4);  // still fixed for now
    archetype_landscape = landscapeArchetypeAlloc(arena, archetype_landscape_alloc_max_capacity);
}

void gamestate_static_initialize(Arena *arena) {
    printTimingStart();
    void *pos = arenaGetPos(arena);
    string8 text = string8_read_file(arena, level_name);
    // printf("file contents = \n%s\n", text.data);
    Array_string8slice lines = string8slice_split_from_string8(arena, text, '\n');
    for (i32 i = 0; i < lines.length - 1; i++) {
        // printf("[%d]:", i);
        // string8slice_print(lines.data[i]);
        Array_string8slice chunk = string8slice_split(arena, lines.data[i], ',');
        void *temp = arenaGetPos(arena);
        char *name = string8slice_to_cstr_temp(arena, chunk.data[0]);
        f32 x = strtof(string8slice_to_cstr_temp(arena, chunk.data[1]), NULL);
        f32 y = strtof(string8slice_to_cstr_temp(arena, chunk.data[2]), NULL);
        f32 z = strtof(string8slice_to_cstr_temp(arena, chunk.data[3]), NULL);
        f32 rx = strtof(string8slice_to_cstr_temp(arena, chunk.data[4]), NULL);
        f32 ry = strtof(string8slice_to_cstr_temp(arena, chunk.data[5]), NULL);
        f32 rz = strtof(string8slice_to_cstr_temp(arena, chunk.data[6]), NULL);
        arenaSetPos(arena, temp);
        if (strcmp(name, "ground") == 0) {
            i32 entityid = entityDataAdd(&archetype_ground->entity_data); 
            // printf("entityid = %d\n", entityid);
            archetype_ground->gfxstate.vaos.data[entityid] = MeshDataArray[resource_mesh_ground].vao; 
            archetype_ground->gfxstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_ground].indices_count; 
            archetype_ground->gfxstate.shaders.data[entityid] = ShaderDataArray[resource_shader_light]; 
            archetype_ground->gfxstate.textures.data[entityid] = TexDataArray[resource_tex_checkerfloor]; 
            archetype_ground->gfxstate.positions.data[entityid] = (vec3s){x, y, z}; 
            archetype_ground->gfxstate.bounding_radii.data[entityid] = 2.f;
        } else if (strcmp(name, "column") == 0) {
            i32 entityid = entityDataAdd(&archetype_ground->entity_data); 
            // printf("entityid = %d\n", entityid);
            archetype_ground->gfxstate.vaos.data[entityid] = MeshDataArray[resource_mesh_column].vao; 
            archetype_ground->gfxstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_column].indices_count; 
            archetype_ground->gfxstate.shaders.data[entityid] = ShaderDataArray[resource_shader_light]; 
            archetype_ground->gfxstate.textures.data[entityid] = TexDataArray[resource_tex_stone]; 
            archetype_ground->gfxstate.positions.data[entityid] = (vec3s){x, y, z}; 
            archetype_ground->gfxstate.bounding_radii.data[entityid] = 4.f;
        } else if (strcmp(name, "wall") == 0) {
            i32 entityid = entityDataAdd(&archetype_static->entity_data);
            archetype_static->gamestate.positions.data[entityid] = (vec3s){x, y, z};
            archetype_static->gamestate.rotations.data[entityid] = (vec3s){rx, ry, rz};
            archetype_static->gamestate.scales.data[entityid] = (vec3s){1.f, 1.f, 1.f};
            archetype_static->gamestate.speeds.data[entityid] = .0f;
            archetype_static->gamestate.shapes.data[entityid] = shape_box;
            archetype_static->dbgstate.vaos.data[entityid] = MeshDataArray[resource_mesh_square].vao;
            archetype_static->dbgstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_square].indices_count;
            archetype_static->dbgstate.shaders.data[entityid] = ShaderDataArray[resource_shader_unlit];
            archetype_static->dbgstate.textures.data[entityid] = TexDataArray[resource_tex_white];
            archetype_static->gfxstate.vaos.data[entityid] = MeshDataArray[resource_mesh_wall].vao;
            archetype_static->gfxstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_wall].indices_count;
            archetype_static->gfxstate.shaders.data[entityid] = ShaderDataArray[resource_shader_light];
            archetype_static->gfxstate.textures.data[entityid] = TexDataArray[resource_tex_stone];
            archetype_static->gfxstate.bounding_radii.data[entityid] = 3.f;
        } else if (strcmp(name, "landscape") == 0) {
            i32 entityid = entityDataAdd(&archetype_landscape->entity_data);
            archetype_landscape->gfxstate.positions.data[entityid] = (vec3s){x, y, z};
            archetype_landscape->gfxstate.rotations.data[entityid] = (vec3s){rx, ry, rz};
            archetype_landscape->gfxstate.scales.data[entityid] = (vec3s){1.f, 1.f, 1.f};
            archetype_landscape->gfxstate.bounding_radii.data[entityid] = 100.f;
            archetype_landscape->gfxstate.shaders.data[entityid] = ShaderDataArray[resource_shader_landscape];
            archetype_landscape->gfxstate.textures_0.data[entityid] = TexDataArray[resource_tex_checkerfloor];
            archetype_landscape->gfxstate.textures_1.data[entityid] = TexDataArray[resource_tex_stone];
            archetype_landscape->gfxstate.textures_2.data[entityid] = TexDataArray[resource_tex_stone];
            archetype_landscape->gfxstate.textures_mask.data[entityid] = TexDataArray[resource_tex_landscape_mask];
            archetype_landscape->gfxstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_landscape].indices_count;
            archetype_landscape->gfxstate.vaos.data[entityid] = MeshDataArray[resource_mesh_landscape].vao;
        } else if (strcmp(name, "angel") == 0) {
            i32 entityid = entityDataAdd(&archetype_static->entity_data);
            archetype_static->gamestate.positions.data[entityid] = (vec3s){x, y, z};
            archetype_static->gamestate.scales.data[entityid] = (vec3s){1.f, 1.f, 1.f};
            archetype_static->gamestate.speeds.data[entityid] = .0f;
            archetype_static->gamestate.shapes.data[entityid] = shape_circle;
            archetype_static->dbgstate.vaos.data[entityid] = MeshDataArray[resource_mesh_circle].vao;
            archetype_static->dbgstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_circle].indices_count;
            archetype_static->dbgstate.shaders.data[entityid] = ShaderDataArray[resource_shader_unlit];
            archetype_static->dbgstate.textures.data[entityid] = TexDataArray[resource_tex_white];
            archetype_static->gfxstate.vaos.data[entityid] = MeshDataArray[resource_mesh_angel].vao;
            archetype_static->gfxstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_angel].indices_count;
            archetype_static->gfxstate.shaders.data[entityid] = ShaderDataArray[resource_shader_light];
            archetype_static->gfxstate.textures.data[entityid] = TexDataArray[resource_tex_stone];
            archetype_static->gfxstate.bounding_radii.data[entityid] = 2.f;
        } else {
            printf("njin::levelparse::unknown type found\n");
        }
    }
    arenaSetPos(arena, pos);
}

void resource_load(GameMemory *memory) {
    // $skeletal_meshes
    // note(ibrahim): the fragility of the animation system is starting to rear its ugly head...
    // since we are using assimp, the logic doesn't really pick up all the bones in `meshSkinSetupRender()`
    // but the animation system does `animationInitialize()` picks up all the bones...
    // we'll just use that for now, which creates a dependency on actually having an animation per skinned mesh
    // we should completely re-implement the animation system in a custom format or debug the current one
    // setup GPU data
    // extract animation information with complete boneinfomap
    printTimingStart();
    // modelSkinLoad(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/anim/charac.fbx");
    bone_uniforms = Array_string8_reserve(&memory->permanent, 100);
    void *pos = arenaGetPos(&memory->permanent);
    for (i32 i = 0; i < 100; i++) {
        string8 s = string8_reserve(&memory->permanent, 32);
        string8_append_cstr(&memory->permanent, &s, "finalBonesMatrices[");
        char buf[16];
        snprintf(buf, sizeof(buf), "%d", i);
        string8_append_cstr(&memory->permanent, &s, buf);
        string8_append_cstr(&memory->permanent, &s, "]");
        Array_string8_append(&memory->permanent, &bone_uniforms, s);
    }
    modelSkinLoad(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/Goat.fbx");
    meshSkinSetupRender(&ModelSkinDataArray[resource_meshskin_goat].meshes.data[0]);
    AnimationDataArray[resource_anim_goat_idle] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/idle.fbx");
    AnimationDataArray[resource_anim_goat_run] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/run.fbx");
    AnimationDataArray[resource_anim_goat_main] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/swipe.fbx");
    AnimationDataArray[resource_anim_goat_shout] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/bash.fbx");
    AnimationDataArray[resource_anim_goat_magic] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/impale.fbx");
    AnimationDataArray[resource_anim_goat_trait] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/trait.fbx");
    AnimationDataArray[resource_anim_goat_power] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/power.fbx");
    AnimationDataArray[resource_anim_goat_dash] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/dash.fbx");
    AnimationDataArray[resource_anim_goat_interact] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/interact.fbx");
    AnimationDataArray[resource_anim_goat_ultimate] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/Goat/anim/ulti.fbx");
    printTimingEnd("goat.fbx");
    printTimingStart();
    modelSkinLoad(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/enemy.fbx");
    meshSkinSetupRender(&ModelSkinDataArray[resource_meshskin_d].meshes.data[0]);
    AnimationDataArray[resource_anim_idle] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/idle.fbx");
    AnimationDataArray[resource_anim_run] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/run.fbx");
    AnimationDataArray[resource_anim_main] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/swipe.fbx");
    AnimationDataArray[resource_anim_shout] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/bash.fbx");
    AnimationDataArray[resource_anim_magic] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/impale.fbx");
    AnimationDataArray[resource_anim_trait] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/trait.fbx");
    AnimationDataArray[resource_anim_power] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/power.fbx");
    AnimationDataArray[resource_anim_dash] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/dash.fbx");
    AnimationDataArray[resource_anim_interact] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/interact.fbx");
    AnimationDataArray[resource_anim_ultimate] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/ulti.fbx");
    AnimationDataArray[resource_anim_swipeslow] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/swipeslow.fbx");
    AnimationDataArray[resource_anim_powerslow] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/anim/powerslow.fbx");
    printTimingEnd("enemy.fbx");


    // $static_meshes
    printTimingStart();
    // i32 m[] = {resource_mesh_circle, resource_mesh_box, resource_mesh_wall, resource_mesh_pig, resource_mesh_crag};
    // MeshDataArray[resource_mesh_pig] = MeshDataInitialize(pig);
    // MeshDataArray[resource_mesh_crag] = MeshDataInitialize(crag);
    MeshDataArray[resource_mesh_column] = MeshDataInitialize("resources/meshes/column.fbx");
    MeshDataArray[resource_mesh_circle] = MeshDataInitialize("resources/meshes/circle.fbx");
    MeshDataArray[resource_mesh_box] = MeshDataInitialize("resources/meshes/box.fbx");
    MeshDataArray[resource_mesh_square] = MeshDataInitialize("resources/meshes/square.fbx");
    MeshDataArray[resource_mesh_wall] = MeshDataInitialize("resources/meshes/wall.fbx");
    MeshDataArray[resource_mesh_ground] = MeshDataInitialize("resources/meshes/ground.fbx");
    MeshDataArray[resource_mesh_angel] = MeshDataInitialize("resources/meshes/angel.fbx");
    MeshDataArray[resource_mesh_sprite] = MeshDataInitialize("resources/meshes/sprite.fbx");
    MeshDataArray[resource_mesh_slash] = MeshDataInitialize("resources/meshes/slash.fbx");
    MeshDataArray[resource_mesh_slashf] = MeshDataInitialize("resources/meshes/slashf.fbx");
    MeshDataArray[resource_mesh_slashp] = MeshDataInitialize("resources/meshes/slashp.fbx");
    MeshDataArray[resource_mesh_slasht] = MeshDataInitialize("resources/meshes/slasht.fbx");
    MeshDataArray[resource_mesh_slashu] = MeshDataInitialize("resources/meshes/slashu.fbx");
    MeshDataArray[resource_mesh_landscape] = MeshDataInitialize("resources/meshes/landscape.fbx");
    // vec3s verts[] = {{1.f, 0.f, 1.f}, {-1.f, 0.f, 1.f}, {0.f, 0.f, 0.f}};;
    visibilitytriangle3 = buildVisibilityTriangle3(3.f, 3.f, .1f);
    MeshDataArray[resource_mesh_triangle] = (MeshData) {
        .indices_count = 3,
        .vertices_count = 3 * 3, // 3 points * 3 floats * sizeof(f32)
        .vertices = (f32 *)&visibilitytriangle3,
        .indices = tidx,
    };
    MeshVAOGenPos(&MeshDataArray[resource_mesh_triangle]);
    // MeshDataArray[resource_mesh_squab].vao = x->meshes.data[0].vao;
    // MeshDataArray[resource_mesh_squab].indices = x->meshes.data[0].indices.data;
    // MeshDataArray[resource_mesh_squab].indices_count = x->meshes.data[0].indices.length;
    // MeshDataArray[resource_mesh_squab].vertices = (f32 *)x->meshes.data[0].vertices.data->pos;
    // MeshDataArray[resource_mesh_squab].vertices_count = x->meshes.data[0].vertices.length;
    // MeshVAOGen(&MeshDataArray->MeshVAOArray[resource_mesh_crag], &MeshDataArray[resource_mesh_crag]);
    // for (i32 meshiter = 0; meshiter < resource_mesh_count; ++meshiter) {
    //     MeshDataArray[resource_mesh_wall] = MeshDataInitialize(wall_vertices, sizeofarray(wall_vertices), wall_indices, sizeofarray(wall_indices));
    //     MeshVAOGen(&MeshVAOArray[resource_mesh_wall], &MeshDataArray[resource_mesh_wall]);
    // }
    printTimingEnd("meshes");

    // $textures
    printTimingStart();
    njinTexture texture = {};
    textureProcess(&texture, "resources/textures/enemy_diffuse_128.png", &TexDataArray[resource_tex_GanfaulDiff]);
    textureProcess(&texture, "resources/textures/hero_diffuse_128.png", &TexDataArray[resource_tex_GanfaulHumanDiff]);
    textureProcess(&texture, "resources/textures/Ganfaul_specular_256.png", &TexDataArray[resource_tex_GanfaulSpec]);
    textureProcess(&texture, "resources/textures/stone_desat_128.png", &TexDataArray[resource_tex_stone]);
    textureProcess(&texture, "resources/textures/white.png", &TexDataArray[resource_tex_white]);
    textureProcess(&texture, "resources/textures/grey.png", &TexDataArray[resource_tex_grey]);
    textureProcess(&texture, "resources/textures/black.png", &TexDataArray[resource_tex_black]);
    textureProcess(&texture, "resources/textures/blueish.png", &TexDataArray[resource_tex_blueish]);
    textureProcess(&texture, "resources/textures/blue.png", &TexDataArray[resource_tex_blue]);
    textureProcess(&texture, "resources/textures/red.png", &TexDataArray[resource_tex_red]);
    textureProcess(&texture, "resources/textures/precast_stone.png", &TexDataArray[resource_tex_checkerfloor]);
    textureProcess(&texture, "resources/textures/checker.png", &TexDataArray[resource_tex_checker]);
    textureProcess(&texture, "resources/textures/checkerfloorSpec.png", &TexDataArray[resource_tex_checkerSpec]);
    textureProcess(&texture, "resources/textures/angel_diffuse_128.png", &TexDataArray[resource_tex_angel]);
    textureProcess(&texture, "resources/textures/angel_specular_128.png", &TexDataArray[resource_tex_angelSpec]);
    textureProcess(&texture, "resources/textures/button_trait.png", &TexDataArray[resource_gui_button_trait]);
    textureProcess(&texture, "resources/textures/button_attack.png", &TexDataArray[resource_gui_button_attack]);
    textureProcess(&texture, "resources/textures/button_power.png", &TexDataArray[resource_gui_button_power]);
    textureProcess(&texture, "resources/textures/button_special.png", &TexDataArray[resource_gui_button_special]);
    textureProcess(&texture, "resources/textures/button_defense.png", &TexDataArray[resource_gui_button_defense]);
    textureProcess(&texture, "resources/textures/button_ultimate.png", &TexDataArray[resource_gui_button_ultimate]);
    textureProcess(&texture, "resources/textures/button_Blink_29_icon.png", &TexDataArray[resource_gui_button_dash]);
    textureProcess(&texture, "resources/textures/button_Degen_Aura_icon.png", &TexDataArray[resource_gui_button_interact]);
    textureProcess(&texture, "resources/textures/button_Dark_Pact_icon.png", &TexDataArray[resource_tex_squabDiff]);
    textureProcess(&texture, "resources/textures/angel_diffuse_alter_1024.png", &TexDataArray[resource_tex_angel_alter]);
    textureProcess(&texture, "resources/textures/fx_sprite_shockwave.png", &TexDataArray[resource_tex_fx_sprite_shockwave]);
    textureProcess(&texture, "resources/textures/lucie-travaux-alpha-texture.png", &TexDataArray[resource_tex_slash]);
    textureProcess(&texture, "resources/textures/NeoColor.png", &TexDataArray[resource_tex_neo]);
    textureProcess(&texture, "resources/textures/Guts.png", &TexDataArray[resource_tex_guts]);
    textureLoadPNGmask(&texture, "resources/textures/mask.png", &TexDataArray[resource_tex_landscape_mask]);
    printTimingEnd("textures");

    // $shaders
    printTimingStart();
    shaderCreate(&memory->transient, &ShaderDataArray[resource_shader_gui].id, "resources/shaders/gui.vert.glsl", "resources/shaders/gui.frag.glsl");
    ShaderDataArray[resource_shader_gui].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_gui].name = "gui";
    shaderCreate(&memory->transient, &ShaderDataArray[resource_shader_action].id, "resources/shaders/gui.vert.glsl", "resources/shaders/action.frag.glsl");
    ShaderDataArray[resource_shader_action].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_action].name = "action";
    shaderCreate(&memory->transient, &ShaderDataArray[resource_shader_unlit].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/unlit.frag.glsl");
    ShaderDataArray[resource_shader_unlit].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_unlit].name = "unlit";
    shaderCreate(&memory->transient, &ShaderDataArray[resource_shader_light].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/light.frag.glsl");
    ShaderDataArray[resource_shader_light].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_light].name = "light";
    shaderCreate(&memory->transient, &ShaderDataArray[resource_shader_skin].id, "resources/shaders/skin.vert.glsl", "resources/shaders/light_mix.frag.glsl");
    ShaderDataArray[resource_shader_skin].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_skin].name = "skin";
    shaderCreate(&memory->transient, &ShaderDataArray[resource_shader_skin_enemy].id, "resources/shaders/skin.vert.glsl", "resources/shaders/light_mix_enemy.frag.glsl");
    ShaderDataArray[resource_shader_skin_enemy].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_skin_enemy].name = "skin_enemy";
    shaderCreate(&memory->transient, &ShaderDataArray[resource_shader_skinunlit].id, "resources/shaders/skin.vert.glsl", "resources/shaders/unlit.frag.glsl");
    ShaderDataArray[resource_shader_skinunlit].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_skinunlit].name = "skin_unlit";
    shaderCreate(&memory->transient, &ShaderDataArray[resource_shader_fx_sprite].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/fx_sprite.frag.glsl");
    ShaderDataArray[resource_shader_fx_sprite].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_fx_sprite].name = "fx_sprite";
    shaderCreate(&memory->transient, &ShaderDataArray[resource_shader_fx_slash].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/fx_slash.frag.glsl");
    ShaderDataArray[resource_shader_fx_slash].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_fx_slash].name = "fx_slash";
    shaderCreate(&memory->transient, &ShaderDataArray[resource_shader_fs_triangle].id, "resources/shaders/fs_triangle.vert.glsl", "resources/shaders/sobel.frag.glsl");
    ShaderDataArray[resource_shader_fs_triangle].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_fs_triangle].name = "fs_triangle";
    shaderCreate(&memory->transient, &ShaderDataArray[resource_shader_landscape].id, "resources/shaders/mesh.vert.glsl", "resources/shaders/splat.frag.glsl");
    ShaderDataArray[resource_shader_landscape].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_landscape].name = "landscape";
    // texture units config
    glUseProgram(ShaderDataArray[resource_shader_unlit].id);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_unlit], "uTexture"), 0);
    glUseProgram(ShaderDataArray[resource_shader_light].id);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "material.diffusemap"), 0);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "material.specularmap"), 1);
    glUseProgram(ShaderDataArray[resource_shader_skin].id);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.diffusemap"), 0);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.specularmap"), 1);
    glUseProgram(ShaderDataArray[resource_shader_skin_enemy].id);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin_enemy], "material.diffusemap"), 0);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin_enemy], "material.specularmap"), 1);
    glUseProgram(ShaderDataArray[resource_shader_landscape].id);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "uTex0"), 0);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "uTex1"), 1);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "uTex2"), 2);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "uMask"), 3);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "material.diffusemap"), 4);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "material.specularmap"), 5);
    printTimingEnd("shaders");

}

void enemy_initialize_entities() {
    for (i32 entity_index = 1; entity_index < archetype_dynamic->entity_data.entity_border; ++entity_index) {
        archetype_dynamic->gamestate.scales.data[entity_index] = (vec3s){.5f, .5f, .5f};
        archetype_dynamic->gamestate.speeds.data[entity_index] = 1.f;
        archetype_dynamic->gamestate.shapes.data[entity_index] = shape_circle;
        archetype_dynamic->dbgstate.vaos.data[entity_index] = MeshDataArray[resource_mesh_circle].vao;
        archetype_dynamic->dbgstate.idxcounts.data[entity_index] = MeshDataArray[resource_mesh_circle].indices_count;
        archetype_dynamic->dbgstate.shaders.data[entity_index] = ShaderDataArray[resource_shader_unlit]; 
        archetype_dynamic->dbgstate.textures.data[entity_index] = TexDataArray[resource_tex_white]; 
        archetype_dynamic->gfxskinstate.modelskins.data[entity_index] = ModelSkinDataArray[resource_meshskin_d]; 
        archetype_dynamic->gfxskinstate.skinnedmeshid.data[entity_index] = resource_meshskin_d;
        archetype_dynamic->gfxskinstate.shaders.data[entity_index] = ShaderDataArray[resource_shader_skin_enemy]; 
        archetype_dynamic->gfxskinstate.textures.data[entity_index] = TexDataArray[resource_tex_red]; 
        archetype_dynamic->attribstate.health.data[entity_index] = 100.f; 
        archetype_dynamic->attribstate.maxhealth.data[entity_index] = 100.f; 
        archetype_dynamic->attribstate.damage.data[entity_index] = 10.f; 
        archetype_dynamic->attribstate.alive.data[entity_index] = true; 
        archetype_dynamic->actionstate.actionactuated.data[entity_index] = false; 
        archetype_dynamic->actionstate.actionstimulus.data[entity_index] = false;
        archetype_dynamic->actionstate.actioninflight.data[entity_index] = false;
        archetype_dynamic->actionstate.actiontime.data[entity_index] = 0.f; 
        archetype_dynamic->actionstate.actionreset.data[entity_index] = animationGetFrames(&AnimationDataArray[resource_anim_main]) * .5f; 
        archetype_dynamic->actionstate.animationtime.data[entity_index] = 0.f; 
        archetype_dynamic->actionstate.animationreset.data[entity_index] = animationGetFrames(&AnimationDataArray[resource_anim_main]);
        archetype_dynamic->actionstate.canmove.data[entity_index] = false;
        archetype_dynamic->actionstate.animstateinitialized.data[entity_index] = StateIdle;
        archetype_dynamic->actionstate.animstates.data[entity_index] = StateIdle;
        // archetype_dynamic->actionstate.animators.data[entity_index] = animatorInitialize(&memory->permanent, &AnimationDataArray[resource_anim_idle]);
        archetype_dynamic->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionMain] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_power], false, false, DamagePierce);
        archetype_dynamic->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionSpecial] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionDefense] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionDash] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionPower] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionTrait] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionUltimate] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        archetype_dynamic->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionInteract] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
    }
}

void enemy_initialize_entities_from_file(GameMemory *memory, const char *level_file) {
    void *pos = arenaGetPos(&memory->transient);

    string8 text = string8_read_file(&memory->transient, level_file);
    Array_string8slice lines = string8slice_split_from_string8(&memory->transient, text, '\n');

    for (i32 i = 0; i < lines.length - 1; i++) {
        // Temp arena for cstr conversions
        void *temp = arenaGetPos(&memory->transient);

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

        arenaSetPos(&memory->transient, temp);

        // ---- ENTITY PARSE ----
        if (strcmp(name, "enemy") == 0) {
            // NOTE: you were using i+1 before; is that deliberate?
            archetype_dynamic->gamestate.positions.data[i + 1] = (vec3s){x, y, z};
        }
        else if (strcmp(name, "wall") == 0) {
            // nothing for now
        }
        else if (strcmp(name, "angel") == 0) {
            // nothing for now
        }
        else {
            printf("njin::levelenemyparse::unknown type found: %s\n", name);
        }
    }

    arenaSetPos(&memory->transient, pos);
}

void enemyInitializePositionRectangular() {
    f32 xpos[3] = {-2.f, 0.f, 4.f};
    f32 z = 2.f;
    for (i32 i = 1; i < archetype_dynamic->entity_data.entity_border; ++i) {
        // i32 EntityIndex = entityDataAdd(&archetype_dynamic->entity_data);
        archetype_dynamic->gamestate.positions.data[i] = (vec3s){xpos[i % 3], 0.f, z};
        if (i % 3 == 0) {
            z += 2.f;
        }
    }
}

void gamestate_dynamic_allocate(Arena *arena) {
    void *pos = arenaGetPos(arena);

    i32 archetype_dynamic_alloc_max_capacity = 0;

    // ---- READ ENEMY FILE ----
    string8 text = string8_read_file(arena, level_enemy_name);
    Array_string8slice lines = string8slice_split_from_string8(arena, text, '\n');

    for (i32 i = 0; i < lines.length; i++) {

        Array_string8slice chunk = string8slice_split(arena, lines.data[i], ',');

        void *temp = arenaGetPos(arena);
        char *name = string8slice_to_cstr_temp(arena, chunk.data[0]);

        if (strcmp(name, "enemy") == 0 ||
            strcmp(name, "enemytype0") == 0 ||   // unused but allowed
            strcmp(name, "enemytype1") == 0)     // unused but allowed
        {
            archetype_dynamic_alloc_max_capacity += 1;
        } else {
            printf("njin::levelparse::unknown type found: %s\n", name);
        }

        arenaSetPos(arena, temp);
    }

    // ---- CLEAN TEMP ----
    arenaSetPos(arena, pos);

    // ---- ALLOCATE ARCHETYPES ----
    archetype_dynamic = dynamicArchetypeAlloc(arena, archetype_dynamic_alloc_max_capacity);

    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_border; ++i) {
        archetype_dynamic->actionstate.animators.data[i] =
            animatorInitialize(arena, &AnimationDataArray[resource_anim_goat_idle]);
    }

    archetype_guibars    = guibarsArchetypeAlloc(arena, archetype_dynamic_alloc_max_capacity);
    archetype_guibuttons = guibuttonsArchetypeAlloc(arena, ButtonCount);
    archetype_sprite     = spriteArchetypeAlloc(arena, 1);
    archetype_slash      = slashArchetypeAlloc(arena, archetype_dynamic_alloc_max_capacity);
}

void gamestate_dynamic_initialize(GameMemory *memory) {
    backgroundcolor = (vec3s) {.x = 0.f, .y = 0.f, .z = 0.f};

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
        entityDataAdd(&archetype_guibuttons->entity_data);
    }

    archetype_sprite->entity_data.entity_length = 0;
    entityDataAdd(&archetype_sprite->entity_data);
    archetype_sprite->vaos.data[0] = MeshDataArray[resource_mesh_sprite].vao;
    archetype_sprite->idxcounts.data[0] = MeshDataArray[resource_mesh_sprite].indices_count;
    archetype_sprite->shaders.data[0] = ShaderDataArray[resource_shader_fx_sprite];
    archetype_sprite->textures.data[0] = TexDataArray[resource_tex_fx_sprite_shockwave];
    archetype_sprite->models.data[0] = glms_mat4_identity();

    archetype_slash->entity_data.entity_length = 0;
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_border; i++) {
        entityDataAdd(&archetype_slash->entity_data);
        if (i == 0) {
            setupAttackEffect(archetype_slash, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
        } else {
            setupAttackEffect(archetype_slash, i, resource_mesh_slashu, resource_shader_fx_slash, resource_tex_slash, slash_timing);
        }
    }

    // dynamic archetype entity id generate
    archetype_dynamic->entity_data.entity_length = 0;
    // Hero is Zero
    EntityHero = entityDataAdd(&archetype_dynamic->entity_data);

    // start from 1 coz player already acquired id above ^
    for (i32 i = 1; i < archetype_dynamic->entity_data.entity_border; ++i) { 
        i32 EntityIndex = entityDataAdd(&archetype_dynamic->entity_data);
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
        archetype_dynamic->actionstate.canmove.data[i] = true;
        archetype_dynamic->actionstate.canrotate.data[i] = true;
    }

    // hero
    // EntityHero = entityDataAdd(&archetype_dynamic->entity_data);
        archetype_dynamic->gamestate.positions.data[EntityHero] = (vec3s){0.f, 0.f, 0.f};
        archetype_dynamic->gamestate.scales.data[EntityHero] = (vec3s){.5f, .5f, .5f};
        // archetype_dynamic->gamestate.scales.data[EntityHero] = (vec3s){1.f, 1.f, 1.f};
        archetype_dynamic->gamestate.speeds.data[EntityHero] = 8.f;
        archetype_dynamic->gamestate.shapes.data[EntityHero] = shape_circle;
        archetype_dynamic->dbgstate.vaos.data[EntityHero] = MeshDataArray[resource_mesh_circle].vao;
        archetype_dynamic->dbgstate.idxcounts.data[EntityHero] = MeshDataArray[resource_mesh_circle].indices_count;
        archetype_dynamic->dbgstate.shaders.data[EntityHero] = ShaderDataArray[resource_shader_unlit];
        archetype_dynamic->dbgstate.textures.data[EntityHero] = TexDataArray[resource_tex_white];

        archetype_dynamic->gfxskinstate.modelskins.data[EntityHero] = ModelSkinDataArray[resource_meshskin_goat];
        archetype_dynamic->gfxskinstate.skinnedmeshid.data[EntityHero] = resource_meshskin_goat;
        archetype_dynamic->gfxskinstate.shaders.data[EntityHero] = ShaderDataArray[resource_shader_skin];
        archetype_dynamic->gfxskinstate.textures.data[EntityHero] = TexDataArray[resource_tex_guts];

        archetype_dynamic->attribstate.health.data[EntityHero] = 100.f;
        archetype_dynamic->attribstate.maxhealth.data[EntityHero] = 100.f;
        archetype_dynamic->attribstate.damage.data[EntityHero] = 20.f;
        archetype_dynamic->attribstate.alive.data[EntityHero] = true;

        archetype_dynamic->actionstate.actionmaincooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.actionspecialcooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.actiondefensecooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.actiondashcooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.actionpowercooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.actiontraitcooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.actionultimatecooldown.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.actioninteractcooldown.data[EntityHero] = 0.f;

        archetype_dynamic->actionstate.actionactuated.data[EntityHero] = false;
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = false;
        archetype_dynamic->actionstate.actioninflight.data[EntityHero] = false;
        archetype_dynamic->actionstate.actiontime.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.actionreset.data[EntityHero] = animationGetFrames(&AnimationDataArray[resource_anim_goat_main]) * .5f;
        archetype_dynamic->actionstate.animationtime.data[EntityHero] = 0.f;
        archetype_dynamic->actionstate.animationreset.data[EntityHero] = animationGetFrames(&AnimationDataArray[resource_anim_goat_main]);
        archetype_dynamic->actionstate.canmove.data[EntityHero] = false;
        archetype_dynamic->actionstate.animstateinitialized.data[EntityHero] = StateIdle;
        archetype_dynamic->actionstate.animstates.data[EntityHero] = StateIdle;
        // archetype_dynamic->actionstate.animators.data[EntityHero] = animatorInitialize(&memory->permanent, &AnimationDataArray[resource_anim_goat_idle]);
        archetype_dynamic->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionMain] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_main], false, false, DamageCleave);
        archetype_dynamic->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionSpecial] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_magic], false, false, DamageCleave);
        archetype_dynamic->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionDefense] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_shout], false, false, DamageCleave);
        archetype_dynamic->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionDash] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_dash], false, false, DamageNone);
        archetype_dynamic->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionPower] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_power], false, false, DamageCleave);
        archetype_dynamic->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionTrait] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_trait], false, false, DamageRadial);
        archetype_dynamic->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionUltimate] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_ultimate], false, false, DamageRadial);
        archetype_dynamic->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionInteract] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_interact], false, false, DamageNone);

    printTimingStart();
    enemy_initialize_entities();
    // enemyInitializePositionRectangular();
    enemy_initialize_entities_from_file(memory, level_enemy_name);
    // cache initial positions
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        archetype_dynamic_initial_positions[i] = archetype_dynamic->gamestate.positions.data[i];
    }
    printTimingEnd("config entities");


    light_sun = (vec3s) {0.3f, -1.0f, -0.3f};
    // light_sun_dif = (vec3s) {1.0f, 0.9f, 0.6}; light_sun_dif = glms_vec3_scale(light_sun_dif, 0.7f);
    light_sun_dif = (vec3s) {0.65f, 0.75f, 1.0f}; light_sun_dif = glms_vec3_scale(light_sun_dif, 1.0f);
    light_sun_amb = (vec3s) {0.24f, 0.17f, 0.30f}; light_sun_amb = glms_vec3_scale(light_sun_amb, 1.0f);
    light_sun_spc = (vec3s) {1.0f, 1.0f, 1.0f}; light_sun_spc = glms_vec3_scale(light_sun_spc, 1.0f);

    archetype_light->entity_data.entity_length = 0;
    light_pt_pos0 = (vec3s) {4.f, 3.f, 4.f};
    EntityLights[0] = gfxStateInit(&archetype_light->entity_data, &archetype_light->gfxstate, light_pt_pos0, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    light_pt_pos1 = (vec3s) {-4.f, 3.f, 4.f};
    EntityLights[1] = gfxStateInit(&archetype_light->entity_data, &archetype_light->gfxstate, light_pt_pos1, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    light_pt_pos2 = (vec3s) {1.f, 3.f, -1.f};
    EntityLights[2] = gfxStateInit(&archetype_light->entity_data, &archetype_light->gfxstate, light_pt_pos2, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    light_pt_pos3 = (vec3s) {-1.f, 3.f, -1.f};
    EntityLights[3] = gfxStateInit(&archetype_light->entity_data, &archetype_light->gfxstate, light_pt_pos3, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);


    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        archetype_dynamic->gfxskinstate.models.data[i] = glms_mat4_identity();
    }
    for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
        archetype_static->gfxstate.models.data[i] = glms_mat4_identity();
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

    // printf("njin::archetype_dynamic.entity_length = %d\n", archetype_dynamic->entity_data.entity_length);
    // printf("njin::archetype_static.entity_length = %d\n", archetype_static->entity_data.entity_length);
    // printf("njin::states initialization::complete\n");
    // puts("");
}

bool frustum_sphere_test(vec3s position, f32 radius, vec4s frustum_planes[6]) {
    for(i32 i = 0; i < 6; ++i) {
        vec4s p = frustum_planes[i];
        f32 distance = glms_dot(position, (vec3s){p.x, p.y, p.z}) + p.w;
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


void gameUpdateAndRender(GameMemory *memory, GameClocks gameclocks, GameInput *input, GameViewport gameviewport, Log *gamelog, FramebufferPayload *game_framebuffer_payload) {
    //---------------------------------------------------------------------------------------------------
    // $initialize
    //---------------------------------------------------------------------------------------------------
    if (!memory->initialized) {
        memory->initialized = true;
        resource_load(memory);
        gamestate_static_allocate(&memory->permanent);
        gamestate_static_initialize(&memory->permanent);
        gamestate_dynamic_allocate(&memory->permanent);
        gamestate_dynamic_initialize(memory);
#ifdef MRT
        createSceneFBO(&game_framebuffer_payload->fbo, &game_framebuffer_payload->color_tex, &game_framebuffer_payload->normal_tex, &game_framebuffer_payload->depth_tex, gameviewport.width, gameviewport.height);
        glGenVertexArrays(1, &game_framebuffer_payload->fsVAO);
#endif
        // $light_config
        glUseProgram(ShaderDataArray[resource_shader_light].id);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].ambient"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].diffuse"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.direction"), light_sun.x, light_sun.y, light_sun.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.ambient"), light_sun_amb.x, light_sun_amb.y, light_sun_amb.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.diffuse"), light_sun_dif.x, light_sun_dif.y, light_sun_dif.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.specular"), light_sun_spc.x, light_sun_spc.y, light_sun_spc.z);

        glUseProgram(ShaderDataArray[resource_shader_skin].id);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].ambient"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].diffuse"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.direction"), light_sun.x, light_sun.y, light_sun.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.ambient"), light_sun_amb.x, light_sun_amb.y, light_sun_amb.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.diffuse"), light_sun_dif.x, light_sun_dif.y, light_sun_dif.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.specular"), light_sun_spc.x, light_sun_spc.y, light_sun_spc.z);

        glUseProgram(ShaderDataArray[resource_shader_landscape].id);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].ambient"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].diffuse"), 0.0f, 0.0f, 0.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[0].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[1].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[2].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].ambient"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.0f); 
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].specular"), 0.0f, 0.0f, 0.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].constant"), 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].linear"), 0.09f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "pointlights[3].quadratic"), 0.032f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "dirlight.direction"), light_sun.x, light_sun.y, light_sun.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "dirlight.ambient"), light_sun_amb.x, light_sun_amb.y, light_sun_amb.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "dirlight.diffuse"), light_sun_dif.x, light_sun_dif.y, light_sun_dif.z);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_landscape], "dirlight.specular"), light_sun_spc.x, light_sun_spc.y, light_sun_spc.z);

    }
    //--------------------------------------------------------------------------------------------------- 
    // $gameloop
    //--------------------------------------------------------------------------------------------------- 
    // log("njin::timing::fps = %f", gameclocks.framespersecond);
    // log("njin::timing::fps = %f", 1 / gameclocks.deltatime);
    // log("njin::timing::deltatime = %fs", gameclocks.deltatime);
    // log("njin::timing::fixedtimestep = %fs", gameclocks.fixedtimestep);
    char *param = "Thread started!";
    DWORD thread_id;
    // HANDLE thread_handle = CreateThread(0, 0, threadProc, param, 0, &thread_id);
    // CloseHandle(thread_handle);

    //--------------------------------------------------------------------------------------------------- 
    // $input
    //--------------------------------------------------------------------------------------------------- 
    // run only on index zero (which is keyboard)
    archetype_dynamic->gamestate.velocities.data[EntityHero].x = 0.f;
    archetype_dynamic->gamestate.velocities.data[EntityHero].z = 0.f;
    const f32 speed = archetype_dynamic->gamestate.speeds.data[EntityHero];
    // controllerindex[0] is keyboard, 1..4 is controllers
    for (i32 controllerindex = 1; controllerindex < sizeofarray(input->Controllers); ++controllerindex) {
        if (input->Controllers[controllerindex].IsAnalogue && input->Controllers[controllerindex].IsConnected) {
            // attackstimulus[EntityHero] = input->Controllers[controllerindex].RightShoulder.EndedDown;
            vec3s rotated_input = (vec3s){input->Controllers[controllerindex].StickAverage.x, 0.f, input->Controllers[controllerindex].StickAverage.z};
            // log("{%f, %f, %f}", rotated_input.x, rotated_input.y, rotated_input.z);
            rotated_input.z *= -1.f;
            rotated_input = glms_vec3_rotate(rotated_input, glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
            // archetype_dynamic->gamestate.velocities.data[EntityHero].x = input->Controllers[controllerindex].StickAverage.x * speed;
            // archetype_dynamic->gamestate.velocities.data[EntityHero].z = input->Controllers[controllerindex].StickAverage.z * speed;
            archetype_dynamic->gamestate.velocities.data[EntityHero].x = rotated_input.x * speed * gameclocks.deltatime;
            archetype_dynamic->gamestate.velocities.data[EntityHero].z = rotated_input.z * speed * gameclocks.deltatime;
        }
    }
    // this would have to be remapped to WASD if different buttons are to be used on the controller
    if (input->Controllers[0].Left.EndedDown) {
        archetype_dynamic->gamestate.velocities.data[EntityHero].x = -speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Right.EndedDown) {
        archetype_dynamic->gamestate.velocities.data[EntityHero].x = speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Up.EndedDown) {
        archetype_dynamic->gamestate.velocities.data[EntityHero].z = -speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Down.EndedDown) {
        archetype_dynamic->gamestate.velocities.data[EntityHero].z = speed * gameclocks.deltatime;
    }
    // BUG: fix this to work with controller, maybe switch between kb/ctrlr mode or just make two separate modes that we switch between
    // archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = input->Controllers[0].RightShoulder.EndedDown;

    archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionNone;
    // mouse
    if (input->MouseButtons[mouse_left].EndedDown) {
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionMain;
    }
    if (input->MouseButtons[mouse_right].EndedDown) {
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionPower;
    }
    // keyboard/controller
    if (AllInputControllersKeyBoolTest(RightShoulder)) { // R
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionUltimate;
    } 
    if (AllInputControllersKeyBoolTest(LeftShoulder)) { // Q
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionTrait;
    } 
    if (AllInputControllersKeyBoolTest(A)) { // Space
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionDash;
    } 
    if (AllInputControllersKeyBoolTest(B)) { // LShift
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionDefense;
    } 
    if (AllInputControllersKeyBoolTest(X)) { // LeftClick
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionMain;
    } 
    if (AllInputControllersKeyBoolTest(Y)) { // E
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionSpecial;
    } 
    if (AllInputControllersKeyBoolTest(Back)) {
        gamestate_dynamic_initialize(memory);
    }
    if (AllInputControllersKeyAnalogueTest(LeftTrigger)) {
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionInteract;
    }
    if (AllInputControllersKeyAnalogueTest(RightTrigger)) {
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionPower;
    }
    // if (last_stimulus == archetype_dynamic->actionstate.actionstimulus.data[EntityHero]) {
    if (last_stimulus != ActionNone) {
        // printf("proc'd stimulus\n");
        archetype_dynamic->actionstate.actionstimulus.data[EntityHero] = ActionNone;
        // if (down_time >= 0.f) {
        //     archetype_dynamic->actionstate.actionstates.data[EntityHero] = ActionNone;
        // }
    }
    // down_time -= gameclocks.fixedtimestep;

    // log(gamelog, "LeftTrigger = %d\n", input->Controllers[0].LeftTrigger);
    // log(gamelog, "RightTrigger = %d\n", input->Controllers[0].RightTrigger);
    // in case of keyboard input for movement
    if (glms_vec3_norm(archetype_dynamic->gamestate.velocities.data[EntityHero]) > 0.f && (input->Controllers[0].Left.EndedDown || input->Controllers[0].Right.EndedDown || input->Controllers[0].Up.EndedDown || input->Controllers[0].Down.EndedDown)) {
        archetype_dynamic->gamestate.velocities.data[EntityHero] = glms_vec3_rotate(archetype_dynamic->gamestate.velocities.data[EntityHero], glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
    }
    // log("%f, %f, %f", archetype_dynamic->gamestate.velocities.data[0].x, archetype_dynamic->gamestate.velocities.data[0].y, archetype_dynamic->gamestate.velocities.data[0].z);

    //--------------------------------------------------------------------------------------------------- 
    // $update
    //--------------------------------------------------------------------------------------------------- 
    // $ai
    //---------------------------------------------------------------------------------------------------
    //// // result = amplitude * sin(period * (x + phase)) + vertical
    //// f32 period = (2.f * Pi) / 8;
    //// f32 result = sin(gameclocks.timeelapsed * 0.001 * period) * archetype_dynamic->gamestate.speeds.data[EntityEnemy0] * gameclocks.deltatime;
    //// archetype_dynamic->gamestate.velocities.data[EntityEnemy0].x = result;
    //// // printf("result = %f\n", result);
    //// // printf("timeel= %llu\n", gameclocks.timeelapsed);
    //// // printf("EntityHero vel = {%f, %f, %f}\n", archetype_dynamic->gamestate.velocities.data[EntityHero].x, gamestate->velocities.data[EntityHero].y, gamestate->velocities.data[EntityHero].z);
    //// // rot += 0.1f;
    //// static f32 val;
    //// val += 1.0f;
    //// // archetype_dynamic->gamestate.rotations.data[EntityEnemy0].x = glm_rad(val);
    //// // archetype_dynamic->gamestate.rotations.data[EntityEnemy0].y = glm_rad(val);
    //// // archetype_dynamic->gamestate.rotations.data[EntityEnemy0].z = glm_rad(val);
    f32 const enemy_aggro_radius = 1.f;
    f32 const enemy_attack_range = 2.f;
    f32 const enemy_return_satisfied_distance = 1.f;
    for (i32 i = 1; i < archetype_dynamic->entity_data.entity_length; ++i) {
        vec3s hero_pos = archetype_dynamic->gamestate.positions.data[EntityHero];
        vec3s enemy_pos = archetype_dynamic->gamestate.positions.data[i];
        vec3s enemy_to_hero = glms_vec3_sub(hero_pos, enemy_pos);
        f32 distance_enemy_to_hero = glms_vec3_norm(enemy_to_hero);
        if (distance_enemy_to_hero < enemy_aggro_radius) {
            vec3s enemy_to_hero_direction = glms_vec3_normalize(enemy_to_hero);
            archetype_dynamic->gamestate.velocities.data[i] = enemy_to_hero_direction;
            if (distance_enemy_to_hero < enemy_attack_range) {
                archetype_dynamic->actionstate.actionstimulus.data[i] = ActionMain;
            } else {
                archetype_dynamic->actionstate.actionstimulus.data[i] = ActionNone;
            }
        } else {
            vec3s enemy_to_initpos =glms_vec3_sub(archetype_dynamic_initial_positions[i], enemy_pos);
            if (glms_vec3_norm(enemy_to_initpos) < enemy_return_satisfied_distance) {
                archetype_dynamic->gamestate.velocities.data[i] = (vec3s){0.f};
            } else {
                vec3s enemy_to_initpos_dir = glms_vec3_normalize(enemy_to_initpos);
                archetype_dynamic->gamestate.velocities.data[i] = enemy_to_initpos_dir;
            }
        }
    }

    // archetype_dynamic->actionstate.actionstimulus.data[EntityEnemy2] = true;

    // $statemachine
    //---------------------------------------------------------------------------------------------------
    // log(gamelog, "animationduration[punch] %f", AnimationDataArray[resource_anim_main].duration);
    // log(gamelog, "animationduration[idle] %f", AnimationDataArray[resource_anim_idle].duration);
    // log(gamelog, "animationduration[shout] %f", animationShout->duration);
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        // $statmachineinputs
        f32 const speed = glms_vec3_norm(glms_vec3_normalize(archetype_dynamic->gamestate.velocities.data[i]));
        // log(gamelog, "speed[%d] = %f", i, speed);
        if (speed == 0.f && archetype_dynamic->actionstate.actioninflight.data[i] == ActionNone) {
            archetype_dynamic->actionstate.animstates.data[i] = StateIdle;
            archetype_dynamic->actionstate.actionstates.data[i] = ActionNone;
        }
        if (speed > 0.f && archetype_dynamic->actionstate.actioninflight.data[i] == ActionNone) {
            archetype_dynamic->actionstate.animstates.data[i] = StateRun;
            archetype_dynamic->actionstate.actionstates.data[i] = ActionNone;
        }
        // archetype_dynamic->actionstate.animstates.data[i] = StateAction;
        // archetype_dynamic->actionstate.actionstates.data[i] = archetype_dynamic->actionstate.actionstimulus.data[i];
        switch (archetype_dynamic->actionstate.actionstimulus.data[i]) {
            case ActionMain: {
                if (archetype_dynamic->actionstate.actionmaincooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animstates.data[i] = StateAction;
                    archetype_dynamic->actionstate.actionstates.data[i] = archetype_dynamic->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionSpecial: {
                if (archetype_dynamic->actionstate.actionspecialcooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animstates.data[i] = StateAction;
                    archetype_dynamic->actionstate.actionstates.data[i] = archetype_dynamic->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionDefense: {
                if (archetype_dynamic->actionstate.actiondefensecooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animstates.data[i] = StateAction;
                    archetype_dynamic->actionstate.actionstates.data[i] = archetype_dynamic->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionDash: {
                if (archetype_dynamic->actionstate.actiondashcooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animstates.data[i] = StateAction;
                    archetype_dynamic->actionstate.actionstates.data[i] = archetype_dynamic->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionPower: {
                if (archetype_dynamic->actionstate.actionpowercooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animstates.data[i] = StateAction;
                    archetype_dynamic->actionstate.actionstates.data[i] = archetype_dynamic->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionTrait: {
                if (archetype_dynamic->actionstate.actiontraitcooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animstates.data[i] = StateAction;
                    archetype_dynamic->actionstate.actionstates.data[i] = archetype_dynamic->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionInteract: {
                if (archetype_dynamic->actionstate.actioninteractcooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animstates.data[i] = StateAction;
                    archetype_dynamic->actionstate.actionstates.data[i] = archetype_dynamic->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionUltimate: {
                if (archetype_dynamic->actionstate.actionultimatecooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animstates.data[i] = StateAction;
                    archetype_dynamic->actionstate.actionstates.data[i] = archetype_dynamic->actionstate.actionstimulus.data[i];
                }
            } break;
            default: {
            } break;
        }
        // $animationstatmachine
        switch (archetype_dynamic->actionstate.animstates.data[i]) {
            case StateIdle: {
                if (archetype_dynamic->actionstate.animstateinitialized.data[i] != StateIdle) {
                    archetype_dynamic->actionstate.animstateinitialized.data[i] = StateIdle;
                    archetype_dynamic->actionstate.animators.data[i].currentanimation = &AnimationDataArray[resource_anim_goat_idle];
                    archetype_dynamic->actionstate.animators.data[i].currentanimationtime = AnimationDataArray[resource_anim_goat_idle].duration;
                }
                archetype_dynamic->actionstate.canmove.data[i] = true;
                archetype_dynamic->actionstate.canrotate.data[i] = true;
                // log("[%d]state:idle          ", i);
            } break;
            case StateRun: {
                if (archetype_dynamic->actionstate.animstateinitialized.data[i] != StateRun) {
                    archetype_dynamic->actionstate.animstateinitialized.data[i] = StateRun;
                    archetype_dynamic->actionstate.animators.data[i].currentanimation = &AnimationDataArray[resource_anim_goat_run];
                    archetype_dynamic->actionstate.animators.data[i].currentanimationtime = AnimationDataArray[resource_anim_goat_run].duration;
                }
                archetype_dynamic->actionstate.canmove.data[i] = true;
                archetype_dynamic->actionstate.canrotate.data[i] = true;
                // log("[%d]state:run           ", i);
           } break;
            case StateAction: {
                if (archetype_dynamic->actionstate.animstateinitialized.data[i] != StateAction) {
                    archetype_dynamic->actionstate.animstateinitialized.data[i] = StateAction;
                    switch (archetype_dynamic->actionstate.actionstimulus.data[i]) {
                        case ActionMain: {
                            if (archetype_dynamic->actionstate.actionmaincooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.actionstates.data[i] = ActionMain;
                                actionstateIntegrate(i, &archetype_dynamic->actionstate, ActionMain);
                                archetype_dynamic->actionstate.actionmaincooldown.data[i] = gpubuffer_buttons_max_state[ButtonAttack];
                                archetype_dynamic->actionstate.actionstimulus.data[i] = ActionNone;
                                if (i == 0) {
                                    setupAttackEffect(archetype_slash, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
                                } else {
                                    setupAttackEffect(archetype_slash, i, resource_mesh_slashp, resource_shader_fx_slash, resource_tex_slash, slashu_timing);
                                }
                                // setupAttackEffect(archetype_slash, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
                                archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionMain: %d proc", archetype_dynamic->actionstate.actionstates.data[EntityHero]);
                                // note(ibrahim): speed = 0 in case action needs to stop pushing
                                // archetype_dynamic->gamestate.speeds.data[i] = 0.f;
                            }
                            // archetype_dynamic->actionstate.actionstates.data[i] = ActionMain;
                            // actionstateIntegrate(i, &archetype_dynamic->actionstate, ActionMain);
                            // log("[%d]actionstate:actionprimary ", i);
                        } break;
                        case ActionSpecial: {
                            if (archetype_dynamic->actionstate.actionspecialcooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.actionstates.data[i] = ActionSpecial;
                                actionstateIntegrate(i, &archetype_dynamic->actionstate, ActionSpecial);
                                archetype_dynamic->actionstate.actionspecialcooldown.data[i] = gpubuffer_buttons_max_state[ButtonSpecial];
                                archetype_dynamic->actionstate.actionstimulus.data[i] = ActionNone;
                                // log(gamelog, "EntityHero: ActionSpecial: %d proc", archetype_dynamic->actionstate.actionstates.data[EntityHero]);
                            }
                            // archetype_dynamic->actionstate.actionstates.data[i] = ActionSpecial;
                            // actionstateIntegrate(i, &archetype_dynamic->actionstate, ActionSpecial);
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDefense: {
                            if (archetype_dynamic->actionstate.actiondefensecooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.actionstates.data[i] = ActionDefense;
                                actionstateIntegrate(i, &archetype_dynamic->actionstate, ActionDefense);
                                archetype_dynamic->actionstate.actiondefensecooldown.data[i] = gpubuffer_buttons_max_state[ButtonDefense];
                                archetype_dynamic->actionstate.actionstimulus.data[i] = ActionNone;
                                setupAttackEffect(archetype_slash, i, resource_mesh_slashf, resource_shader_fx_slash, resource_tex_slash, slashf_timing);
                                archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionDefense: %d proc", archetype_dynamic->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDash: {
                            if (archetype_dynamic->actionstate.actiondashcooldown.data[i] <= 0.f) {
                                // printf("I just executed actiondashcooldown!");
                                archetype_dynamic->actionstate.actionstates.data[i] = ActionDash;
                                actionstateIntegrate(i, &archetype_dynamic->actionstate, ActionDash);
                                archetype_dynamic->actionstate.actiondashcooldown.data[i] = gpubuffer_buttons_max_state[ButtonDash];
                                archetype_dynamic->actionstate.actionstimulus.data[i] = ActionNone;
                                // log(gamelog, "EntityHero: ActionDash: %d proc", archetype_dynamic->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionPower: {
                            if (archetype_dynamic->actionstate.actionpowercooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.actionstates.data[i] = ActionPower;
                                actionstateIntegrate(i, &archetype_dynamic->actionstate, ActionPower);
                                archetype_dynamic->actionstate.actionpowercooldown.data[i] = gpubuffer_buttons_max_state[ButtonPower];
                                archetype_dynamic->actionstate.actionstimulus.data[i] = ActionNone;
                                setupAttackEffect(archetype_slash, i, resource_mesh_slashp, resource_shader_fx_slash, resource_tex_slash, slashp_timing);
                                archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionPower: %d proc", archetype_dynamic->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionTrait: {
                            if (archetype_dynamic->actionstate.actiontraitcooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.actionstates.data[i] = ActionTrait;
                                actionstateIntegrate(i, &archetype_dynamic->actionstate, ActionTrait);
                                archetype_dynamic->actionstate.actiontraitcooldown.data[i] = gpubuffer_buttons_max_state[ButtonTrait];
                                archetype_dynamic->actionstate.actionstimulus.data[i] = ActionNone;
                                archetype_sprite->is_active.data[i] = true;
                                setupAttackEffect(archetype_slash, i, resource_mesh_slasht, resource_shader_fx_slash, resource_tex_slash, slasht_timing);
                                archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionTrait: %d proc", archetype_dynamic->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionInteract: {
                            if (archetype_dynamic->actionstate.actioninteractcooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.actionstates.data[i] = ActionInteract;
                                actionstateIntegrate(i, &archetype_dynamic->actionstate, ActionInteract);
                                archetype_dynamic->actionstate.actioninteractcooldown.data[i] = 10.f;
                                archetype_dynamic->actionstate.actionstimulus.data[i] = ActionNone;
                                // log(gamelog, "EntityHero: ActionInteract: %d proc", archetype_dynamic->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionUltimate: {
                            if (archetype_dynamic->actionstate.actionultimatecooldown.data[i] <= 0.f) {
                                archetype_dynamic->actionstate.actionstates.data[i] = ActionUltimate;
                                actionstateIntegrate(i, &archetype_dynamic->actionstate, ActionUltimate);
                                archetype_dynamic->actionstate.actionultimatecooldown.data[i] = gpubuffer_buttons_max_state[ButtonUltimate];
                                archetype_dynamic->actionstate.actionstimulus.data[i] = ActionNone;
                                setupAttackEffect(archetype_slash, i, resource_mesh_slashu, resource_shader_fx_slash, resource_tex_slash, slashu_timing);
                                archetype_slash->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionUltimate: %d proc", archetype_dynamic->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionNone: {
                            archetype_dynamic->actionstate.actionstates.data[i] = ActionNone;
                            // warning! test this case
                            // archetype_dynamic->actionstate.actionstates.data[i] = ActionNone;
                            // log("[%d]actionstate:actionnone    ", i);
                        } break;
                        default: {
                        } break;
                    }
                }
                if (archetype_dynamic->actionstate.actionstates.data[i] != archetype_dynamic->actionstate.actionstimulus.data[i]) {
                    archetype_dynamic->actionstate.actioninflight.data[i] = archetype_dynamic->actionstate.actionstates.data[i];
                }
                // log(gamelog, "[%d]state:action        ", i);
            } break;
            default: {
            } break;
        }
    }
    // log actionstates
    log(gamelog, "[EntityHero]");
    log(gamelog, "actionstimulus: %d", archetype_dynamic->actionstate.actionstimulus.data[EntityHero]);
    log(gamelog, "actionstates: %d", archetype_dynamic->actionstate.actionstates.data[EntityHero]);
    log(gamelog, "actioninflight: %d", archetype_dynamic->actionstate.actioninflight.data[EntityHero]);
    log(gamelog, "actionactuated: %d", archetype_dynamic->actionstate.actionactuated.data[EntityHero]);
    log(gamelog, "animationtime: %f", archetype_dynamic->actionstate.animationtime.data[EntityHero]);
    log(gamelog, "animationreset: %f", archetype_dynamic->actionstate.animationreset.data[EntityHero]);
    log(gamelog, "actiontime: %f", archetype_dynamic->actionstate.actiontime.data[EntityHero]);
    log(gamelog, "actionreset: %f", archetype_dynamic->actionstate.actionreset.data[EntityHero]);
    log(gamelog, "currentanimationtime: %f", archetype_dynamic->actionstate.animators.data[EntityHero].currentanimationtime);
    log(gamelog, "+-------------------------+");

    // $advancetimers
    //---------------------------------------------------------------------------------------------------
    // for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
    //     if (archetype_dynamic->actionstate.actioninflight.data[i] > ActionNone) {
    //         archetype_dynamic->actionstate.animationtime.data[i] += gameclocks.deltatime;
    //         archetype_dynamic->actionstate.actiontime.data[i] += gameclocks.deltatime;
    //     }
    // }

    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        switch (archetype_dynamic->actionstate.actioninflight.data[i]) {
            case ActionNone: {
            } break;
            case ActionMain: {
                // if (archetype_dynamic->actionstate.actionmaincooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionSpecial: {
                // if (archetype_dynamic->actionstate.actionspecialcooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionDefense: {
                // if (archetype_dynamic->actionstate.actiondefensecooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionDash: {
                // if (archetype_dynamic->actionstate.actiondashcooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionPower: {
                // if (archetype_dynamic->actionstate.actionpowercooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionTrait: {
                // if (archetype_dynamic->actionstate.actiontraitcooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionUltimate: {
                // if (archetype_dynamic->actionstate.actionultimatecooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionInteract: {
                // if (archetype_dynamic->actionstate.actioninteractcooldown.data[i] == 0.f) {
                    archetype_dynamic->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    archetype_dynamic->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionCount: {
                __debugbreak();
            } break;
        }
    }
    // log cooldowns
    // log(gamelog, "state:action[%d]        ", archetype_dynamic->actionstate.actionstates.data[0]);
    // log(gamelog, "EntityHero: main = %f", archetype_dynamic->actionstate.actionmaincooldown.data[0]);
    // log(gamelog, "EntityHero: special = %f", archetype_dynamic->actionstate.actionspecialcooldown.data[0]);
    // log(gamelog, "EntityHero: defense = %f", archetype_dynamic->actionstate.actiondefensecooldown.data[0]);
    // log(gamelog, "EntityHero: dash = %f", archetype_dynamic->actionstate.actiondashcooldown.data[0]);
    // log(gamelog, "EntityHero: power = %f", archetype_dynamic->actionstate.actionpowercooldown.data[0]);
    // log(gamelog, "EntityHero: trait = %f", archetype_dynamic->actionstate.actiontraitcooldown.data[0]);
    // log(gamelog, "EntityHero: ultimate = %f", archetype_dynamic->actionstate.actionultimatecooldown.data[0]);
    // log(gamelog, "EntityHero: interact = %f", archetype_dynamic->actionstate.actioninteractcooldown.data[0]);
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        archetype_dynamic->actionstate.actionmaincooldown.data[i]  = glm_clamp(archetype_dynamic->actionstate.actionmaincooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonAttack]);
        archetype_dynamic->actionstate.actionspecialcooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.actionspecialcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonSpecial]);
        archetype_dynamic->actionstate.actiondefensecooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.actiondefensecooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDefense]);
        archetype_dynamic->actionstate.actiondashcooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.actiondashcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDash]);
        archetype_dynamic->actionstate.actionpowercooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.actionpowercooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonPower]);
        archetype_dynamic->actionstate.actiontraitcooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.actiontraitcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonTrait]);
        archetype_dynamic->actionstate.actionultimatecooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.actionultimatecooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonUltimate]);
        archetype_dynamic->actionstate.actioninteractcooldown.data[i] = glm_clamp(archetype_dynamic->actionstate.actioninteractcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonInteract]);
    }

    // $damage
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        if (archetype_dynamic->actionstate.actioninflight.data[i] > ActionNone) {
            damageProcessType(&memory->permanent, archetype_dynamic, i, archetype_dynamic->actionstate.actioninflight.data[i]);
        }
    }

    // if (archetype_dynamic->actionstate.actioninflight.data[EntityHero] == ActionMain) {
    //     printf("hero is action main\n");
    //     __debugbreak();
    // }

    // $reset
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        if (archetype_dynamic->actionstate.animationtime.data[i] >= archetype_dynamic->actionstate.animationreset.data[i]) {
            archetype_dynamic->actionstate.animationtime.data[i] = 0.f;
            archetype_dynamic->actionstate.actioninflight.data[i] = ActionNone;
            archetype_dynamic->actionstate.actiontime.data[i] = 0.f;
            archetype_dynamic->actionstate.actionactuated.data[i] = false;
            archetype_dynamic->actionstate.actionstimulus.data[i] = ActionNone;
            // archetype_sprite->is_active.data[i] = false;
            // down_time = 1.f;
        }

        f32 action_time = archetype_dynamic->actionstate.actiontime.data[i];
		f32 action_reset = archetype_dynamic->actionstate.actionreset.data[i];
        if ((archetype_dynamic->actionstate.actiontime.data[i] >= archetype_dynamic->actionstate.actionreset.data[i])) {
            archetype_dynamic->actionstate.actiontime.data[i] = 0.f;
            // archetype_dynamic->actionstate.actionactuated.data[i] = false;
        }
    }
    last_stimulus = archetype_dynamic->actionstate.actionstimulus.data[EntityHero];

    // $death
    //---------------------------------------------------------------------------------------------------
    // log("health[EntityHero] = %f", archetype_dynamic->attribstate.health.data[EntityHero]);
    // log("health[EntityEnemy0] = %f", archetype_dynamic->attribstate.health.data[1]);
    // log("health[EntityEnemy1] = %f", archetype_dynamic->attribstate.health.data[2]);
    // log("health[EntityEnemy2] = %f", archetype_dynamic->attribstate.health.data[3]);
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        // printf("health[%d] = %f\n", i, archetype_dynamic->attribstate.health.data[i]);
        if (archetype_dynamic->attribstate.health.data[i] == 0.f) {
            archetype_dynamic->gamestate.positions.data[i] = (vec3s){1000.f, 1000.f, 1000.f};
        }
    }

    // $integration
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        if (archetype_dynamic->actionstate.canmove.data[i]) {
            archetype_dynamic->gamestate.velocities.data[i] = glms_vec3_normalize(archetype_dynamic->gamestate.velocities.data[i]);
            // printf("delta = %f\n", gameclocks.deltatime);
            // printf("speed = %f\n", archetype_dynamic->gamestate.speeds.data[i]);
            // printf("speed x delta = %f\n", archetype_dynamic->gamestate.speeds.data[i] * gameclocks.deltatime);
            archetype_dynamic->gamestate.velocities.data[i] = glms_vec3_scale(archetype_dynamic->gamestate.velocities.data[i], archetype_dynamic->gamestate.speeds.data[i] * gameclocks.deltatime);
            archetype_dynamic->gamestate.positions.data[i] = glms_vec3_add(archetype_dynamic->gamestate.positions.data[i], archetype_dynamic->gamestate.velocities.data[i]);
        }
        if (archetype_dynamic->actionstate.canrotate.data[i]) {
            gameStateSetAngleToVelocity(&archetype_dynamic->gamestate, i);
        }
        if (archetype_dynamic->actionstate.actioninflight.data[i] == ActionDash) {
        }
    }

    // log(gamelog, "EntityHero velocity = %f, %f, %f", archetype_dynamic->gamestate.velocities.data[EntityHero].x, archetype_dynamic->gamestate.velocities.data[EntityHero].y, archetype_dynamic->gamestate.velocities.data[EntityHero].z);
    // log(gamelog, "EntityHero rotation = %f, %f, %f", archetype_dynamic->gamestate.rotations.data[EntityHero].x, archetype_dynamic->gamestate.rotations.data[EntityHero].y, archetype_dynamic->gamestate.rotations.data[EntityHero].z);
    if (archetype_dynamic->actionstate.actionstates.data[EntityHero] == ActionDash) {
        vec3s dash_direction_step = (vec3s){0.f, 0.f, 1.f};
        dash_direction_step = glms_vec3_rotate(dash_direction_step, archetype_dynamic->gamestate.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dash_direction_step = glms_vec3_normalize(dash_direction_step);
        dash_direction_step = glms_vec3_scale(dash_direction_step, gameclocks.deltatime * 15.f);
        archetype_dynamic->gamestate.positions.data[EntityHero] = glms_vec3_add(archetype_dynamic->gamestate.positions.data[EntityHero], dash_direction_step);
    }
    if (archetype_dynamic->actionstate.actionstates.data[EntityHero] == ActionSpecial) {
        vec3s dash_direction_step = (vec3s){0.f, 0.f, 1.f};
        dash_direction_step = glms_vec3_rotate(dash_direction_step, archetype_dynamic->gamestate.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dash_direction_step = glms_vec3_normalize(dash_direction_step);
        dash_direction_step = glms_vec3_scale(dash_direction_step, gameclocks.deltatime * 11.f);
        archetype_dynamic->gamestate.positions.data[EntityHero] = glms_vec3_add(archetype_dynamic->gamestate.positions.data[EntityHero], dash_direction_step);
    }
    // archetype_dynamic->gamestate.rotations.data[EntityHero].y;
    logTimingStart();
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        animatorUpdateAnimation(&memory->permanent, &archetype_dynamic->actionstate.animators.data[i], &ModelSkinDataArray[archetype_dynamic->gfxskinstate.skinnedmeshid.data[i]].meshes.data[0], gameclocks.deltatime);
    }
    logTimingEnd(gamelog, "animatorUpdateAnimation");

    // for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
    //     archetype_static->gamestate.velocities.data[i] = glms_vec3_normalize(archetype_static->gamestate.velocities.data[i]);
    //     archetype_static->gamestate.velocities.data[i] = glms_vec3_scale(archetype_static->gamestate.velocities.data[i], archetype_static->gamestate.speeds.data[i] * gameclocks.deltatime);
    //     archetype_static->gamestate.positions.data[i] = glms_vec3_add(archetype_static->gamestate.positions.data[i], archetype_static->gamestate.velocities.data[i]);
    // }

    // $collisions
    //---------------------------------------------------------------------------------------------------
    const i32 max_pass_count = 3;
    for (i32 pass = 0; pass < max_pass_count; ++pass) {
        for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
            for (i32 j = 0; j < archetype_static->entity_data.entity_length; ++j) {
                collide(&archetype_dynamic->gamestate, i, &archetype_static->gamestate, j);
            }
        }
    }

#define BRUTEFORCE
#ifdef BRUTEFORCE
    logTimingStart();
    for (i32 pass = 0; pass < max_pass_count; ++pass) {
        for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
            for (i32 j = 0; j < archetype_dynamic->entity_data.entity_length; ++j) {
                collideCirclesSystem(&archetype_dynamic->gamestate, i, &archetype_dynamic->gamestate, j);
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
                    collideCirclesSystem(&archetype_dynamic->gamestate, i, &archetype_dynamic->gamestate, j);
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
    mat4s cameramodel = glms_mat4_identity();
    view = glms_translate(view, (vec3s){0.f, 0.f, -30.f});
    view = glms_rotate(view, glm_rad(45.f), (vec3s){1.f, 0.f, 0.f});
    view = glms_rotate(view, glm_rad(-45.f), (vec3s){0.f, 1.f, 0.f});
    view = glms_rotate(view, glm_rad(0.f), (vec3s){0.f, 0.f, 1.f});
    vec3s invpos = glms_vec3_scale(archetype_dynamic->gamestate.positions.data[EntityHero], -1.f);
    cameramodel = glms_translate(cameramodel, invpos);
    view = glms_mat4_mul(view, cameramodel);
    glms_frustum_planes(glms_mat4_mul(proj, view), frustum_planes);
    mat4s inv_view = glms_mat4_inv(view);
    cam_pos = (vec3s){inv_view.col[3].x, inv_view.col[3].y, inv_view.col[3].z};

    // $gui
    //---------------------------------------------------------------------------------------------------
    guiview = glms_mat4_identity();
    guiproj = glms_ortho(0.f, cast(f32, gameviewport.width), 0.f, cast(f32, gameviewport.height), 0.1f, 100.f);
    guiview = glms_translate(guiview, (vec3s){cast(f32, gameviewport.width) * .5f, cast(f32, gameviewport.height) * .5f, -.1f});
    for (i32 i = 0; i < 1; ++i) {
        // vec3s enemypos = archetype_dynamic->gamestate.positions.data[1];
        //---------------------------------------------------------------------------------------------------
        guimodel = glms_mat4_identity();
        // guimodel = glms_translate(guimodel, (vec3s){-.8f, -.8f, 0.f});
        guimodel = glms_translate(guimodel, (vec3s){0.f, 0.f, 0.f});
        guimodel = glms_rotate_x(guimodel, 0.f);
        guimodel = glms_rotate_y(guimodel, 0.f);
        guimodel = glms_rotate_z(guimodel, 0.f);
        guimodel = glms_scale(guimodel, (vec3s){10.f, 10.f, 10.f});
        // f32 hpscale = (archetype_dynamic->attribstate.health.data[EntityHero] / 1000.f) * .1f;
        // guimodel = glms_scale(guimodel, (vec3s){hpscale, .05f, 1.f});
        // guimodel = glms_scale(guimodel, (vec3s){gameviewport.width * .5f, 10.f, 10.f});
    }

    // $mouse deprojection
    //---------------------------------------------------------------------------------------------------
    // printf("rot = %f\n", rot);
    // gamestate->models.data[EntityHero] = glms_translate(gamestate->models.data[EntityHero], (vec3s){((f32)input->MousePos.x / (1024.f / 4.f)) - 2.f, (((f32)input->MousePos.y / (576.f / 4.f)) * -1.f) + 2.f, 0.f});
    // gamestate->models.data[EntityHero] = glms_translate(gamestate->models.data[EntityHero], gamestate->positions.data[EntityHero]);
    // gamestate->models.data[EntityHero] = glms_rotate(gamestate->models.data[EntityHero], glm_rad(rot), (vec3s){1.f, 0.f, 1.f});
    static_local bool s = true;
    // printf("%d\n", input->MouseButtons[0].EndedDown);
    if (input->MouseButtons[0].EndedDown) { s = false; } else { s = true; }
    // glUniform1f(glGetUniformLocation(gamestate->shaders.data[EntityHero], "scl"), s);
    // // glUniform3f(glGetUniformLocation(gamestate->shaders.data[EntityHero], "inputPos"), input->MousePos.x, 0.f, 0.f);
    // // glUniform3f(glGetUniformLocation(gamestate->shaders.data[EntityHero], "inputPos"), 0.f, 0.f, 0.f);

    // $models
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        archetype_dynamic->gfxskinstate.models.data[i] = glms_mat4_identity();
        archetype_dynamic->gfxskinstate.models.data[i] = glms_translate(archetype_dynamic->gfxskinstate.models.data[i], archetype_dynamic->gamestate.positions.data[i]);
        archetype_dynamic->gfxskinstate.models.data[i] = glms_rotate_x(archetype_dynamic->gfxskinstate.models.data[i], archetype_dynamic->gamestate.rotations.data[i].x);
        archetype_dynamic->gfxskinstate.models.data[i] = glms_rotate_y(archetype_dynamic->gfxskinstate.models.data[i], archetype_dynamic->gamestate.rotations.data[i].y);
        archetype_dynamic->gfxskinstate.models.data[i] = glms_rotate_z(archetype_dynamic->gfxskinstate.models.data[i], archetype_dynamic->gamestate.rotations.data[i].z);
        // archetype_dynamic->gfxskinstate.models.data[i] = glms_scale(archetype_dynamic->gfxskinstate.models.data[i], archetype_dynamic->gamestate.scales.data[i]);
        archetype_dynamic->gfxskinstate.models.data[i] = glms_scale(archetype_dynamic->gfxskinstate.models.data[i], (vec3s){.01f, .01f, .01f});
    }
    for (i32 i = 0; i < archetype_guibars->entity_data.entity_length; ++i) {
        vec3s pos = archetype_dynamic->gamestate.positions.data[i];
        pos.y += 2.f;
        const f32 guiscalex = 0.5f;
        const f32 guiscaley = 0.05f;
        archetype_guibars->guibarsstate.models.data[i] = glms_mat4_identity();
        archetype_guibars->guibarsstate.models.data[i] = glms_translate(archetype_guibars->guibarsstate.models.data[i], pos);
        archetype_guibars->guibarsstate.models.data[i] = glms_rotate_z(archetype_guibars->guibarsstate.models.data[i], glm_rad(0.f));
        archetype_guibars->guibarsstate.models.data[i] = glms_rotate_y(archetype_guibars->guibarsstate.models.data[i], glm_rad(45.f));
        archetype_guibars->guibarsstate.models.data[i] = glms_rotate_x(archetype_guibars->guibarsstate.models.data[i], glm_rad(-45.f));
        archetype_guibars->guibarsstate.models.data[i] = glms_scale(archetype_guibars->guibarsstate.models.data[i], (vec3s){guiscalex, guiscaley, 1.f});
    }
    for (i32 i = 0; i < archetype_guibuttons->entity_data.entity_length; ++i) {
        // vec3s pos = archetype_dynamic->gamestate.positions.data[i];
        // vec3s pos = (vec3s){0.f};
        vec3s pos = archetype_dynamic->gamestate.positions.data[0];
        const f32 guiscalex = 0.5f;
        const f32 guiscaley = 0.5f;
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_mat4_identity();
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[i], pos);
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_rotate_z(archetype_guibuttons->gui_buttons_state.models.data[i], glm_rad(0.f));
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_rotate_y(archetype_guibuttons->gui_buttons_state.models.data[i], glm_rad(45.f));
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_rotate_x(archetype_guibuttons->gui_buttons_state.models.data[i], glm_rad(-45.f));
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_scale(archetype_guibuttons->gui_buttons_state.models.data[i], (vec3s){guiscalex, guiscaley, 1.f});
    }
    for (i32 i = 0; i < archetype_guibuttons->entity_data.entity_length; ++i) {
        f32 movement = -10.f;
        f32 increment = (f32)i * 3.f;
        archetype_guibuttons->gui_buttons_state.models.data[i] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[i], (vec3s){movement + increment, -8.f, 0.f});
    }
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonTrait] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonTrait], (vec3s){-6.5f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonAttack] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonAttack], (vec3s){-4.0f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonPower] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonPower], (vec3s){-1.5f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonSpecial] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonSpecial], (vec3s){1.5f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonDefense] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonDefense], (vec3s){4.f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonUltimate] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonUltimate], (vec3s){6.5f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonDash] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonDash], (vec3s){-8.5f, -8.f, 0.f});
    // archetype_guibuttons->gui_buttons_state.models.data[ButtonInteract] = glms_translate(archetype_guibuttons->gui_buttons_state.models.data[ButtonInteract], (vec3s){-10.5f, -8.f, 0.f});
    for (i32 i = 0; i < archetype_sprite->entity_data.entity_length; ++i) {
        vec3s pos = archetype_dynamic->gamestate.positions.data[0];
        archetype_sprite->models.data[i] = glms_mat4_identity();
        archetype_sprite->models.data[i] = glms_translate(archetype_sprite->models.data[i], pos);
        archetype_sprite->models.data[i] = glms_rotate_z(archetype_sprite->models.data[i], glm_rad(0.f));
        archetype_sprite->models.data[i] = glms_rotate_y(archetype_sprite->models.data[i], glm_rad(0.f));
        archetype_sprite->models.data[i] = glms_rotate_x(archetype_sprite->models.data[i], glm_rad(-90.f));
        f32 const sprite_scale = 3.f;
        archetype_sprite->models.data[i] = glms_scale(archetype_sprite->models.data[i], (vec3s){sprite_scale, sprite_scale, sprite_scale});
    }
    for (i32 i = 0; i < archetype_slash->entity_data.entity_border; ++i) {
        vec3s pos = archetype_dynamic->gamestate.positions.data[i];
        vec3s rot = archetype_dynamic->gamestate.rotations.data[i];
        archetype_slash->models.data[i] = glms_mat4_identity();
        archetype_slash->models.data[i] = glms_translate(archetype_slash->models.data[i], pos);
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
        tmodel = glms_translate(tmodel, archetype_dynamic->gamestate.positions.data[EntityHero]);
        tmodel = glms_rotate_x(tmodel, archetype_dynamic->gamestate.rotations.data[EntityHero].x);
        tmodel = glms_rotate_y(tmodel, archetype_dynamic->gamestate.rotations.data[EntityHero].y);
        tmodel = glms_rotate_z(tmodel, archetype_dynamic->gamestate.rotations.data[EntityHero].z);
        tmodel = glms_scale(tmodel, (vec3s){1.f, 1.f, 1.f});
    }
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        archetype_dynamic->dbgstate.models.data[i] = glms_mat4_identity();
        archetype_dynamic->dbgstate.models.data[i] = glms_translate(archetype_dynamic->dbgstate.models.data[i], archetype_dynamic->gamestate.positions.data[i]);
        archetype_dynamic->dbgstate.models.data[i] = glms_rotate_x(archetype_dynamic->dbgstate.models.data[i], archetype_dynamic->gamestate.rotations.data[i].x);
        archetype_dynamic->dbgstate.models.data[i] = glms_rotate_y(archetype_dynamic->dbgstate.models.data[i], archetype_dynamic->gamestate.rotations.data[i].y);
        archetype_dynamic->dbgstate.models.data[i] = glms_rotate_z(archetype_dynamic->dbgstate.models.data[i], archetype_dynamic->gamestate.rotations.data[i].z);
        archetype_dynamic->dbgstate.models.data[i] = glms_scale(archetype_dynamic->dbgstate.models.data[i], archetype_dynamic->gamestate.scales.data[i]);
    }
#endif
    // for (i32 i = 0; i < 1; ++i) {
    //     archetype_dynamic->gfxskinstate.models.data[i] = glms_mat4_identity();
    //     archetype_dynamic->gfxskinstate.models.data[i] = glms_translate(archetype_dynamic->gfxskinstate.models.data[i], archetype_dynamic->gamestate.positions.data[i]);
    //     archetype_dynamic->gfxskinstate.models.data[i] = glms_rotate_x(archetype_dynamic->gfxskinstate.models.data[i], archetype_dynamic->gamestate.rotations.data[i].x);
    //     archetype_dynamic->gfxskinstate.models.data[i] = glms_rotate_y(archetype_dynamic->gfxskinstate.models.data[i], archetype_dynamic->gamestate.rotations.data[i].y);
    //     archetype_dynamic->gfxskinstate.models.data[i] = glms_rotate_z(archetype_dynamic->gfxskinstate.models.data[i], archetype_dynamic->gamestate.rotations.data[i].z);
    //     archetype_dynamic->gfxskinstate.models.data[i] = glms_scale(archetype_dynamic->gfxskinstate.models.data[i], archetype_dynamic->gamestate.scales.data[i]);
    //     archetype_dynamic->dbgstate.models.data[i] = archetype_dynamic->gfxskinstate.models.data[i];
    // }
    for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
        archetype_static->gfxstate.models.data[i] = glms_mat4_identity();
        archetype_static->gfxstate.models.data[i] = glms_translate(archetype_static->gfxstate.models.data[i], archetype_static->gamestate.positions.data[i]);
        archetype_static->gfxstate.models.data[i] = glms_rotate_x(archetype_static->gfxstate.models.data[i], archetype_static->gamestate.rotations.data[i].x);
        archetype_static->gfxstate.models.data[i] = glms_rotate_y(archetype_static->gfxstate.models.data[i], archetype_static->gamestate.rotations.data[i].y);
        archetype_static->gfxstate.models.data[i] = glms_rotate_z(archetype_static->gfxstate.models.data[i], archetype_static->gamestate.rotations.data[i].z);
        archetype_static->gfxstate.models.data[i] = glms_scale(archetype_static->gfxstate.models.data[i], archetype_static->gamestate.scales.data[i]);
        archetype_static->dbgstate.models.data[i] = archetype_static->gfxstate.models.data[i];
        // archetype_static->gfxstate.models.data[i] = archetype_static->gamestate.models.data[i];
    }
    for (i32 i = 0; i < archetype_ground->entity_data.entity_length; ++i) {
        archetype_ground->gfxstate.models.data[i] = glms_mat4_identity();
        archetype_ground->gfxstate.models.data[i] = glms_translate(archetype_ground->gfxstate.models.data[i], archetype_ground->gfxstate.positions.data[i]);
        // archetype_ground->gfxstate.models.data[i] = glms_rotate_x(archetype_ground->gfxstate.models.data[i], archetype_ground->gfxstate.rotations.data[i].x);
        // archetype_ground->gfxstate.models.data[i] = glms_rotate_y(archetype_ground->gfxstate.models.data[i], archetype_ground->gfxstate.rotations.data[i].y);
        // archetype_ground->gfxstate.models.data[i] = glms_rotate_z(archetype_ground->gfxstate.models.data[i], archetype_ground->gfxstate.rotations.data[i].z);
        // archetype_ground->gfxstate.models.data[i] = glms_scale(archetype_ground->gfxstate.models.data[i], archetype_ground->gfxstate.scales.data[i]);
        // archetype_ground->dbgstate.models.data[i] = archetype_ground->gfxstate.models.data[i];
        // archetype_ground->gfxstate.models.data[i] = archetype_ground->gfxstate.models.data[i];
    }
    for (i32 i = 0; i < archetype_landscape->entity_data.entity_length; ++i) {
        archetype_landscape->gfxstate.models.data[i] = glms_mat4_identity();
        archetype_landscape->gfxstate.models.data[i] = glms_translate(archetype_landscape->gfxstate.models.data[i], archetype_landscape->gfxstate.positions.data[i]);
        // archetype_landscape->gfxstate.models.data[i] = glms_rotate_x(archetype_landscape->gfxstate.models.data[i], archetype_landscape->gfxstate.rotations.data[i].x);
        // archetype_landscape->gfxstate.models.data[i] = glms_rotate_y(archetype_landscape->gfxstate.models.data[i], archetype_landscape->gfxstate.rotations.data[i].y);
        // archetype_landscape->gfxstate.models.data[i] = glms_rotate_z(archetype_landscape->gfxstate.models.data[i], archetype_landscape->gfxstate.rotations.data[i].z);
        // archetype_landscape->gfxstate.models.data[i] = glms_scale(archetype_landscape->gfxstate.models.data[i], archetype_landscape->gfxstate.scales.data[i]);
        // archetype_landscape->dbgstate.models.data[i] = archetype_landscape->gfxstate.models.data[i];
        // archetype_landscape->gfxstate.models.data[i] = archetype_landscape->gfxstate.models.data[i];
    }
    for (i32 i = 0; i < archetype_light->entity_data.entity_length; ++i) {
        archetype_light->gfxstate.models.data[i] = glms_mat4_identity();
        // log("light archetype pos = %f, %f, %f", archetype_light->gfxstate.positions.data[i].x, archetype_light->gfxstate.positions.data[i].y, archetype_light->gfxstate.positions.data[i].z);
        archetype_light->gfxstate.models.data[i] = glms_translate(archetype_light->gfxstate.models.data[i], archetype_light->gfxstate.positions.data[i]);
        archetype_light->gfxstate.models.data[i] = glms_rotate_x(archetype_light->gfxstate.models.data[i], archetype_light->gfxstate.rotations.data[i].x);
        archetype_light->gfxstate.models.data[i] = glms_rotate_x(archetype_light->gfxstate.models.data[i], archetype_light->gfxstate.rotations.data[i].y);
        archetype_light->gfxstate.models.data[i] = glms_rotate_x(archetype_light->gfxstate.models.data[i], archetype_light->gfxstate.rotations.data[i].z);
        archetype_light->gfxstate.models.data[i] = glms_scale(archetype_light->gfxstate.models.data[i], archetype_light->gfxstate.scales.data[i]);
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
    void *memory_position = NULL;
    Array_i32 frustum_cull_indices;
    memory_position = arenaGetPos(&memory->transient);
    frustum_cull_indices = Array_i32_reserve(&memory->transient, 1024);

    for (i32 i = 0; i < archetype_ground->entity_data.entity_length; ++i) {
        if(frustum_sphere_test(archetype_ground->gfxstate.positions.data[i], archetype_ground->gfxstate.bounding_radii.data[i], frustum_planes)) {
            Array_i32_append(&memory->transient, &frustum_cull_indices, i);
        }
    }
    // log(gamelog, "frustum_cull_indices.length = %llu", frustum_cull_indices.length);
    // for (i32 i = 0; i < archetype_ground->entity_data.entity_length; ++i) {
    for (i32 i = 0; i < frustum_cull_indices.length; ++i) {
        i32 index = frustum_cull_indices.data[i];
        glUseProgram(archetype_ground->gfxstate.shaders.data[index].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_ground->gfxstate.textures.data[index]);
        glActiveTexture(GL_TEXTURE1);
        // glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_checkerfloor]);
        glBindTexture(GL_TEXTURE_2D, archetype_ground->gfxstate.textures.data[index]);
        glUniform3f(shaderUniformGet(&memory->permanent, &archetype_ground->gfxstate.shaders.data[index], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &archetype_ground->gfxstate.shaders.data[index], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &archetype_ground->gfxstate.shaders.data[index], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &archetype_ground->gfxstate.shaders.data[index], "material.shininess"), 32.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &archetype_ground->gfxstate.shaders.data[index], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_ground->gfxstate.shaders.data[index], "model"), 1, GL_FALSE, &archetype_ground->gfxstate.models.data[index].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_ground->gfxstate.shaders.data[index], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_ground->gfxstate.shaders.data[index], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(archetype_ground->gfxstate.vaos.data[index]);
        glDrawElements(GL_TRIANGLES, archetype_ground->gfxstate.idxcounts.data[index], GL_UNSIGNED_INT, 0);
    }
    frustum_cull_indices.length = frustum_cull_indices.border = 0;
    arenaSetPos(&memory->transient, memory_position);

    for (i32 i = 0; i < archetype_landscape->entity_data.entity_length; ++i) {
        glUseProgram(archetype_landscape->gfxstate.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_landscape->gfxstate.textures_0.data[i]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, archetype_landscape->gfxstate.textures_1.data[i]);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, archetype_landscape->gfxstate.textures_2.data[i]);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, archetype_landscape->gfxstate.textures_mask.data[i]);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        glUniform3f(shaderUniformGet(&memory->permanent, &archetype_landscape->gfxstate.shaders.data[i], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &archetype_landscape->gfxstate.shaders.data[i], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &archetype_landscape->gfxstate.shaders.data[i], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &archetype_landscape->gfxstate.shaders.data[i], "material.shininess"), 32.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &archetype_landscape->gfxstate.shaders.data[i], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_landscape->gfxstate.shaders.data[i], "model"), 1, GL_FALSE, &archetype_landscape->gfxstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_landscape->gfxstate.shaders.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_landscape->gfxstate.shaders.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        // glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_landscape->gfxstate.shaders.data[i], "uTiling0"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(archetype_landscape->gfxstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, archetype_landscape->gfxstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    // printf("LANDSCAPE ENTITY COUNT: %d\n", archetype_landscape->entity_data.entity_length);
    // for (i32 i = 0; i < archetype_landscape->entity_data.entity_length; ++i) {
    //     printf("L%d: vao=%u idx=%u tex0=%u tex1=%u tex2=%u mask=%u\n",
    //         i,
    //         archetype_landscape->gfxstate.vaos.data[i],
    //         archetype_landscape->gfxstate.idxcounts.data[i],
    //         archetype_landscape->gfxstate.textures_0.data[i],
    //         archetype_landscape->gfxstate.textures_1.data[i],
    //         archetype_landscape->gfxstate.textures_2.data[i],
    //         archetype_landscape->gfxstate.textures_mask.data[i]
    //     );
    // }

    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        Array_mat4s transforms = archetype_dynamic->actionstate.animators.data[i].finalbonematrices;
        glUseProgram(archetype_dynamic->gfxskinstate.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_dynamic->gfxskinstate.textures.data[i]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, archetype_dynamic->gfxskinstate.textures.data[i]);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.shininess"), 32.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "proj"), 1, GL_FALSE, &proj.m00);
        static f32 star_shader_time_variable = 0.f;
        star_shader_time_variable += gameclocks.deltatime * .01f;
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "time"), star_shader_time_variable);
        for (i32 k = 0; k < transforms.length - 1; k++) {
            glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], (char *)bone_uniforms.data[k].data), 1, GL_FALSE, &transforms.data[k].m00);
        }
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "model"), 1, GL_FALSE, &archetype_dynamic->gfxskinstate.models.data[i].m00);
        glBindVertexArray(archetype_dynamic->gfxskinstate.modelskins.data[i].meshes.data[0].vao);
        glDrawElements(GL_TRIANGLES, archetype_dynamic->gfxskinstate.modelskins.data[i].meshes.data[0].indices.length, GL_UNSIGNED_INT, 0);
    }

    memory_position = arenaGetPos(&memory->transient);
    for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
        if(frustum_sphere_test(archetype_static->gamestate.positions.data[i], archetype_static->gfxstate.bounding_radii.data[i], frustum_planes)) {
            Array_i32_append(&memory->transient, &frustum_cull_indices, i);
        }
    }
    // log(gamelog, "frustum_cull_indices.length = %llu", frustum_cull_indices.length);
    // for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
    for (i32 i = 0; i < frustum_cull_indices.length; ++i) {
        i32 index = frustum_cull_indices.data[i];
        glUseProgram(archetype_static->gfxstate.shaders.data[index].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_static->gfxstate.textures.data[index]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, archetype_static->gfxstate.textures.data[index]);
        glUniform3f(shaderUniformGet(&memory->permanent, &archetype_static->gfxstate.shaders.data[index], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &archetype_static->gfxstate.shaders.data[index], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &archetype_static->gfxstate.shaders.data[index], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &archetype_static->gfxstate.shaders.data[index], "material.shininess"), 32.0f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->gfxstate.shaders.data[index], "model"), 1, GL_FALSE, &archetype_static->gfxstate.models.data[index].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->gfxstate.shaders.data[index], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->gfxstate.shaders.data[index], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(archetype_static->gfxstate.vaos.data[index]);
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
        glDrawElements(GL_TRIANGLES, archetype_static->gfxstate.idxcounts.data[index], GL_UNSIGNED_INT, 0);
    }
    frustum_cull_indices.length = frustum_cull_indices.border = 0;
    arenaSetPos(&memory->transient, memory_position);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    for (i32 i = 0; i < archetype_slash->entity_data.entity_border; ++i) {
        // if (archetype_slash->is_active.data[i]) {
            glUseProgram(archetype_slash->shaders.data[i].id);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, archetype_slash->textures.data[i]);
            // log(gamelog, "ranges{%f, %f}", archetype_slash->frame_ranges.data[i].x, archetype_slash->frame_ranges.data[i].y);
            if (i == 0) {
                glUniform4f(shaderUniformGet(&memory->permanent, &archetype_slash->shaders.data[i], "uColor"), 0.0f, 0.5f, 1.0f, 1.0f);
            } else {
                glUniform4f(shaderUniformGet(&memory->permanent, &archetype_slash->shaders.data[i], "uColor"), 1.0f, 0.0f, 1.0f, 1.0f);
            }
            glUniform1f(shaderUniformGet(&memory->permanent, &archetype_slash->shaders.data[i], "uStartTime"), archetype_slash->frame_ranges.data[i].x * gameclocks.fixedtimestep);
            glUniform1f(shaderUniformGet(&memory->permanent, &archetype_slash->shaders.data[i], "uEndTime"), archetype_slash->frame_ranges.data[i].y * gameclocks.fixedtimestep);
            glUniform1f(shaderUniformGet(&memory->permanent, &archetype_slash->shaders.data[i], "uTime"), archetype_slash->frame_elapsed_times.data[i]);
            // log(gamelog, "time elapsed: %f", (f32)gameclocks.timeelapsed);
            archetype_slash->frame_elapsed_times.data[i] += gameclocks.fixedtimestep;
            // archetype_slash->frame_indices.data[i] += 1;
            glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_slash->shaders.data[i], "model"), 1, GL_FALSE, &archetype_slash->models.data[i].m00);
            glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_slash->shaders.data[i], "view"), 1, GL_FALSE, &view.m00);
            glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_slash->shaders.data[i], "proj"), 1, GL_FALSE, &proj.m00);
            glBindVertexArray(archetype_slash->vaos.data[i]);
            glDrawElements(GL_TRIANGLES, archetype_slash->idxcounts.data[i], GL_UNSIGNED_INT, 0);
        // }
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glBindVertexArray(0);

    // for (i32 i = 0; i < archetype_light->entity_data.entity_length; ++i) {
    //     glUseProgram(archetype_light->gfxstate.shaders.data[i].id);
    //     glActiveTexture(GL_TEXTURE0);
    //     glBindTexture(GL_TEXTURE_2D, archetype_light->gfxstate.textures.data[i]);
    //     glUniform4f(shaderUniformGet(&memory->permanent, &archetype_light->gfxstate.shaders.data[i], "Color"), 1.0f, 1.0f, 1.0f, 1.0f);
    //     glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_light->gfxstate.shaders.data[i], "model"), 1, GL_FALSE, &archetype_light->gfxstate.models.data[i].m00);
    //     glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_light->gfxstate.shaders.data[i], "view"), 1, GL_FALSE, &view.m00);
    //     glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_light->gfxstate.shaders.data[i], "proj"), 1, GL_FALSE, &proj.m00);
    //     glBindVertexArray(archetype_light->gfxstate.vaos.data[i]);
    //     glDrawElements(GL_TRIANGLES, archetype_light->gfxstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    // }

#ifdef DEBUGRENDER
    glDisable(GL_DEPTH_TEST);
    for (i32 i = 0; i < archetype_dynamic->entity_data.entity_length; ++i) {
        glUseProgram(archetype_dynamic->dbgstate.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_dynamic->dbgstate.textures.data[i]);
        glUniform4f(shaderUniformGet(&memory->permanent, &archetype_dynamic->dbgstate.shaders.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        // glUniform4f(shaderUniformGet(&memory->permanent, &archetype_dynamic->dbgstate.shaders.data[i], "ColorNonExistent"), 0.0f, 1.0f, 0.0f, 1.0f);
        // ropsCheckError_();
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_dynamic->dbgstate.shaders.data[i], "model"), 1, GL_FALSE, &archetype_dynamic->dbgstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_dynamic->dbgstate.shaders.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_dynamic->dbgstate.shaders.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(archetype_dynamic->dbgstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, archetype_dynamic->dbgstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < archetype_static->entity_data.entity_length; ++i) {
        glUseProgram(archetype_static->dbgstate.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_static->dbgstate.textures.data[i]);
        glUniform4f(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "model"), 1, GL_FALSE, &archetype_static->dbgstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(archetype_static->dbgstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, archetype_static->dbgstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < 3; ++i) {
        glUseProgram(archetype_static->dbgstate.shaders.data[i].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_static->dbgstate.textures.data[i]);
        glUniform4f(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "Color"), 1.0f, 0.0f, 1.0f, 1.0f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "model"), 1, GL_FALSE, &tptsmodl[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "proj"), 1, GL_FALSE, &proj.m00);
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
        glUniform4f(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "Color"), 1.0f, 0.0f, 1.0f, 0.3f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "model"), 1, GL_FALSE, &tmodel.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &archetype_static->dbgstate.shaders.data[i], "proj"), 1, GL_FALSE, &proj.m00);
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
    for (i32 i = 0; i < archetype_guibars->entity_data.entity_length; ++i) {
        glUseProgram(ShaderDataArray[resource_shader_gui].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        glUniform4f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "Color"), 1.0f, 0.0f, 0.0f, 1.0f);
        f32 hpscale = archetype_dynamic->attribstate.health.data[i] / archetype_dynamic->attribstate.maxhealth.data[i];
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "normalized_health"), hpscale);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "model"), 1, GL_FALSE, &archetype_guibars->guibarsstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(MeshDataArray[resource_mesh_sprite].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_sprite].indices_count, GL_UNSIGNED_INT, 0);
    }

    guibuttonCopyDataToGPUBuffer(archetype_dynamic, gpubuffer_buttons_state, ButtonCount);
    for (i32 i = 0; i < ButtonCount; ++i) {
        glUseProgram(ShaderDataArray[resource_shader_action].id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, archetype_guibuttons->gui_buttons_state.textures.data[i]);
        glUniform4f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "Color"), 1.0f, 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "normalized_value"), gpubuffer_buttons_state[i] / gpubuffer_buttons_max_state[i]);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "model"), 1, GL_FALSE, &archetype_guibuttons->gui_buttons_state.models.data[i].m00);
        // glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "model"), 1, GL_FALSE, &archetype_dynamic->gfxskinstate.models.data[EntityHero].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(MeshDataArray[resource_mesh_sprite].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_sprite].indices_count, GL_UNSIGNED_INT, 0);
    }
    glEnable(GL_DEPTH_TEST);

    return;
}
