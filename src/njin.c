#include "njin.h"

#include "cglm/struct/mat4.h"
#include "gamestate.h"
#include "sops.h"
#include "shops.h"
#include "strops.h"

// meshes
// #include "models/pig.h"
// #include "models/crag.h"
// #include "models/column.h"
#include "models/angel.h"
#include "models/circle.h"
#include "models/box.h"
#include "models/square.h"
#include "models/wall.h"
#include "models/ground.h"
#include "models/sprite.h"
#include "models/slash.h"
#include "models/slashf.h"
#include "models/slashp.h"
#include "models/slasht.h"
#include "models/slashu.h"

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
// global 
//---------------------------------------------------------------------------------------------------
vec2s const slash_timing = {7.f, 40.f};
vec2s const slashf_timing = {13.f, 38.f};
vec2s const slashp_timing = {22.f, 60.f};
vec2s const slasht_timing = {0.f, 60.f};
vec2s const slashu_timing = {15.f, 75.f};
vec3s cam_pos;

void setupAttackEffect(SlashArchetype const *slash_archetype, i32 const index, ResourceMeshId const resource_mesh_id, ResourceShaderId const resource_shader_id, ResourceTextureId const resource_texture_id, vec2s const frame_ranges) {
    slash_archetype->vaos.data[index] = MeshDataArray[resource_mesh_id].vao;
    slash_archetype->idxcounts.data[index] = MeshDataArray[resource_mesh_id].indices_count;
    slash_archetype->shaders.data[index] = ShaderDataArray[resource_shader_id];
    slash_archetype->textures.data[index] = TexDataArray[resource_texture_id];
    slash_archetype->models.data[index] = glms_mat4_identity();
    // slash_archetype->is_active.data[index] = true;
    slash_archetype->frame_ranges.data[index] = frame_ranges;
}

// archetypes
static_global StaticArchetype *static_archetype = NULL;
static_global GroundArchetype *ground_archetype = NULL;
static_global LightArchetype *light_archetype = NULL;
static_global DynamicArchetype *dynamic_archetype = NULL;
static_global GuiBarsArchetype *guibars_archetype = NULL;
static_global GuiButtonsArchetype *guibuttons_archetype = NULL;
static_global SpriteArchetype *sprite_archetype = NULL;
static_global SlashArchetype *slash_archetype = NULL;

// MVP perspective matrices
mat4s view;
mat4s proj;
mat4s model;
vec4s frustum_planes[6];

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

bstring finalbonesmatricesaccessor;
bstring emptystring;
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
vec3s dynamic_archetype_initial_positions[1024];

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
void gridUpdateEntities(Arena *arena, DynamicArchetype *dynamic_archetype, f32 cellsize) {
    grid = Map_Array_i32_create(arena);
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; i++) {
        vec3s pos = dynamic_archetype->gamestate.positions.data[i];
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

void damageApplyPierce(Arena *arena, DynamicArchetype *dynamic_archetype) {
    // printf("execute: damageApplyPierce\n");
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        for (i32 j = 0; j < dynamic_archetype->entity_data.entity_length; ++j) {
            if (i != j) {
                // log("{%d, %d}, isfacing: %d", i, j, isFacing(&dynamic_archetype->gamestate, i, j, 3.f));
                //  && dynamic_archetype->actionstate.animationtime.data[i] < dynamic_archetype->actionstate.actionreset.data[i] + 0.1f
                // if (dynamic_archetype->actionstate.actionactuated.data[i] == false) { }
                // printf("isfacing: %d\n", isFacing(&dynamic_archetype->gamestate, i, j, 3.f));
                // printf("actiontime >= actionreset: %d\n", dynamic_archetype->actionstate.actiontime.data[i] >= dynamic_archetype->actionstate.actionreset.data[i]);
                // printf("actionactuated: %d\n", dynamic_archetype->actionstate.actionactuated.data[i] == false);
                if (isFacing(&dynamic_archetype->gamestate, i, j, 3.f) && 
                    dynamic_archetype->actionstate.actiontime.data[i] >= dynamic_archetype->actionstate.actionreset.data[i] && 
                    dynamic_archetype->actionstate.actionactuated.data[i] == false) {
                        dynamic_archetype->actionstate.actionactuated.data[i] = true;
                        // do damage
                        damageApply(&dynamic_archetype->attribstate, i, j);
                        // dynamic_archetype->attribstate.health.data[j] -= dynamic_archetype->attribstate.damage.data[i];
                        // dynamic_archetype->attribstate.health.data[j] = glm_clamp(dynamic_archetype->attribstate.health.data[j], 0.f, dynamic_archetype->attribstate.maxhealth.data[j]);
                }
            }
        }
    }
}

void damageApplyCleaved(Arena *arena, DynamicArchetype *dynamic_archetype, i32 entityid) {
    // printf("execute: damageApplyCleaved\n");
    // log("entityheropos = {%f, %f, %f}", dynamic_archetype->gamestate.positions.data[entityid].x, dynamic_archetype->gamestate.positions.data[entityid].y, dynamic_archetype->gamestate.positions.data[entityid].z); 
    // log("tpos0 = {%f, %f, %f}", visibilitytriangle4.p0.x, visibilitytriangle4.p0.y, visibilitytriangle4.p0.z);
    // log("tpos1 = {%f, %f, %f}", visibilitytriangle4.p1.x, visibilitytriangle4.p1.y, visibilitytriangle4.p1.z);
    // log("tpos2 = {%f, %f, %f}", visibilitytriangle4.p2.x, visibilitytriangle4.p2.y, visibilitytriangle4.p2.z);
    // NOTE: Arena sub_arena = arenaFrame(&current_arena)
    void *pos = arenaGetPos(arena);
    visibilitytriangle4 = buildVisibilityTriangle4FromTriangle3(visibilitytriangle3); // object space
    tmodel = glms_mat4_identity();
    tmodel = glms_translate(tmodel, dynamic_archetype->gamestate.positions.data[entityid]);
    tmodel = glms_rotate_x(tmodel, dynamic_archetype->gamestate.rotations.data[entityid].x);
    tmodel = glms_rotate_y(tmodel, dynamic_archetype->gamestate.rotations.data[entityid].y);
    tmodel = glms_rotate_z(tmodel, dynamic_archetype->gamestate.rotations.data[entityid].z);
    tmodel = glms_scale(tmodel, (vec3s){1.f, 1.f, 1.f});
    visibilitytriangle4.p0 = glms_mat4_mulv(tmodel, visibilitytriangle4.p0);
    visibilitytriangle4.p1 = glms_mat4_mulv(tmodel, visibilitytriangle4.p1);
    visibilitytriangle4.p2 = glms_mat4_mulv(tmodel, visibilitytriangle4.p2);
    Array_i32 entitiestodamage = {0};
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        if (i != entityid) {
            if (isInsideTriangle(&dynamic_archetype->gamestate, entityid, i, visibilitytriangle4)) {
                Array_i32_append(arena, &entitiestodamage, i);
            }
        }
    }
    // log("entitiestodamage.length = %llu", entitiestodamage.length);
    if ((dynamic_archetype->actionstate.actiontime.data[entityid] >= dynamic_archetype->actionstate.actionreset.data[entityid]) && 
        dynamic_archetype->actionstate.actionactuated.data[entityid] == false) {
        dynamic_archetype->actionstate.actionactuated.data[entityid] = true;
        if (entitiestodamage.length > 0) {
            for (i32 i = 0; i < entitiestodamage.length; ++i) {
                damageApply(&dynamic_archetype->attribstate, entityid, entitiestodamage.data[i]);
            }
        }
    }
    Array_i32_destroy(arena, &entitiestodamage);
    arenaSetPos(arena, pos);
}

void damageApplyRadial(Arena *arena, DynamicArchetype *dynamic_archetype, i32 entityid) {
    void *pos = arenaGetPos(arena);
    // printf("execute: damageApplyRadial\n");
    Array_i32 entitiestodamage = {0};
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        if (i != entityid) {
            if (isInsideRadius(&dynamic_archetype->gamestate, entityid, i, 3.f)) {
                Array_i32_append(arena, &entitiestodamage, i);
            }
        }
    }
    // log("entitiestodamage.length = %llu", entitiestodamage.length);
    if (entitiestodamage.length > 0) {
        if (dynamic_archetype->actionstate.actiontime.data[entityid] >= dynamic_archetype->actionstate.actionreset.data[entityid] && 
            dynamic_archetype->actionstate.actionactuated.data[entityid] == false) {
            dynamic_archetype->actionstate.actionactuated.data[entityid] = true;
            for (i32 i = 0; i < entitiestodamage.length; ++i) {
                i32 entityidtodamage = entitiestodamage.data[i];
                damageApply(&dynamic_archetype->attribstate, entityid, entityidtodamage);
            }
        }
    }
    Array_i32_destroy(arena, &entitiestodamage);
    arenaSetPos(arena, pos);
}
// action could come from stimulus or from `action` variable
// action here gets reset to zero
void damageProcessType(Arena *arena, DynamicArchetype *dynamic_archetype, i32 entityid, Action action) {
    switch (dynamic_archetype->actionstate.actionstatepayloads.data[entityid].actionstatefragments.data[action].damagetype) {
        case DamagePierce: {
            damageApplyPierce(arena, dynamic_archetype);
        } break;
        case DamageCleave: {
            damageApplyCleaved(arena, dynamic_archetype, entityid);
        } break;
        case DamageRadial: {
            damageApplyRadial(arena, dynamic_archetype, entityid);
        } break;
        case DamageCount: {
            __debugbreak();
        } break;
        default:
            // printf("default: %d\n", dynamic_archetype->actionstate.actionstatepayloads.data[entityid].actionstatefragments.data[action].damagetype);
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

void gameStateStaticAllocate(Arena *arena) {
    i32 static_archetype_alloc_max_capacity = 0;
    i32 ground_archetype_alloc_max_capacity = 0;
    // ...
    const char *filename = level_name;
    FILE *fileinput;
    struct bstrList *lines;
    bstring buffer;
    if(NULL != (fileinput = fopen(filename, "r"))) {
        buffer = bread((bNread) fread, fileinput);
        fclose(fileinput);
        if(NULL != (lines = bsplit(buffer, '\n'))) {
            for(i32 i = 0; i < lines->qty - 1; ++i) {
                struct bstrList *linechunks = bsplit(lines->entry[i], ',');
                char *name = bdata(linechunks->entry[0]);
                if(strcmp(name, "ground") == 0) {
                    ground_archetype_alloc_max_capacity += 1;
                } else if (strcmp(name, "angel") == 0) {
                    static_archetype_alloc_max_capacity += 1;
                } else if (strcmp(name, "wall") == 0) {
                    static_archetype_alloc_max_capacity += 1;
                } else {
                    printf("njin::levelparse::unknown type found\n");
                }
                bstrListDestroy(linechunks);
            }
            bstrListDestroy(lines);
        } else {
            printf("njin::unable to split file from '\n'\n");
        }
    } else {
        printf("njin::unable to read file %s \n", filename);
    }
    static_archetype = staticArchetypeAlloc(arena, static_archetype_alloc_max_capacity);
    ground_archetype = groundArchetypeAlloc(arena, ground_archetype_alloc_max_capacity);
    light_archetype = lightArchetypeAlloc(arena, 4);
}

void gamestateStaticInitialize() {
    printTimingStart();
    const char *filename = level_name;
    FILE *fileinput;
    struct bstrList *lines;
    bstring buffer;
    if (NULL != (fileinput = fopen(filename, "r"))) {
        buffer = bread((bNread) fread, fileinput);
        fclose(fileinput);
        if (NULL != (lines = bsplit(buffer, '\n'))) {
            for (i32 i = 0; i < lines->qty - 1; ++i) { // -1 coz extra line
                // printf("line = %s\n", bdata(lines->entry[i]));
                struct bstrList *linechunks = bsplit(lines->entry[i], ',');
                // printf("\tlinechunk[0] = %s\n", bdata(linechunks->entry[0]));
                // printf("\tlinechunk[1] = %s\n", bdata(linechunks->entry[1]));
                // printf("\tlinechunk[2] = %s\n", bdata(linechunks->entry[2]));
                // printf("\tlinechunk[3] = %s\n", bdata(linechunks->entry[3]));
                char *endptr = "";
                char *name = bdata(linechunks->entry[0]);
                float x = strtof(bdata(linechunks->entry[1]), &endptr);
                float y = strtof(bdata(linechunks->entry[2]), &endptr);
                float z = strtof(bdata(linechunks->entry[3]), &endptr);
                // printf("\tx = %f\n", x);
                // printf("\ty = %f\n", y);
                // printf("\tz = %f\n", z);
                if (strcmp(name, "ground") == 0) {
                    i32 entityid = entityDataAdd(&ground_archetype->entity_data); 
                    // printf("entityid = %d\n", entityid);
                    ground_archetype->gfxstate.vaos.data[entityid] = MeshDataArray[resource_mesh_ground].vao; 
                    ground_archetype->gfxstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_ground].indices_count; 
                    ground_archetype->gfxstate.shaderPrograms.data[entityid] = ShaderDataArray[resource_shader_light]; 
                    ground_archetype->gfxstate.textures.data[entityid] = TexDataArray[resource_tex_checkerfloor]; 
                    ground_archetype->gfxstate.positions.data[entityid] = (vec3s){x, y, z}; 
                    ground_archetype->gfxstate.bounding_radii.data[entityid] = 2.f;
                } else if (strcmp(name, "wall") == 0) {
                    i32 entityid = entityDataAdd(&static_archetype->entity_data);
                    static_archetype->gamestate.positions.data[entityid] = (vec3s){x, y, z};
                    static_archetype->gamestate.scales.data[entityid] = (vec3s){1.f, 1.f, 1.f};
                    static_archetype->gamestate.speeds.data[entityid] = .0f;
                    static_archetype->gamestate.shapes.data[entityid] = shape_box;
                    static_archetype->dbgstate.vaos.data[entityid] = MeshDataArray[resource_mesh_square].vao;
                    static_archetype->dbgstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_square].indices_count;
                    static_archetype->dbgstate.shaderPrograms.data[entityid] = ShaderDataArray[resource_shader_unlit];
                    static_archetype->dbgstate.textures.data[entityid] = TexDataArray[resource_tex_white];
                    static_archetype->gfxstate.vaos.data[entityid] = MeshDataArray[resource_mesh_wall].vao;
                    static_archetype->gfxstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_wall].indices_count;
                    static_archetype->gfxstate.shaderPrograms.data[entityid] = ShaderDataArray[resource_shader_light];
                    static_archetype->gfxstate.textures.data[entityid] = TexDataArray[resource_tex_stone];
                    static_archetype->gfxstate.bounding_radii.data[entityid] = 3.f;
                } else if (strcmp(name, "angel") == 0) {
                    i32 entityid = entityDataAdd(&static_archetype->entity_data);
                    static_archetype->gamestate.positions.data[entityid] = (vec3s){x, y, z};
                    static_archetype->gamestate.scales.data[entityid] = (vec3s){1.f, 1.f, 1.f};
                    static_archetype->gamestate.speeds.data[entityid] = .0f;
                    static_archetype->gamestate.shapes.data[entityid] = shape_circle;
                    static_archetype->dbgstate.vaos.data[entityid] = MeshDataArray[resource_mesh_circle].vao;
                    static_archetype->dbgstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_circle].indices_count;
                    static_archetype->dbgstate.shaderPrograms.data[entityid] = ShaderDataArray[resource_shader_unlit];
                    static_archetype->dbgstate.textures.data[entityid] = TexDataArray[resource_tex_white];
                    static_archetype->gfxstate.vaos.data[entityid] = MeshDataArray[resource_mesh_angel].vao;
                    static_archetype->gfxstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_angel].indices_count;
                    static_archetype->gfxstate.shaderPrograms.data[entityid] = ShaderDataArray[resource_shader_light];
                    static_archetype->gfxstate.textures.data[entityid] = TexDataArray[resource_tex_angel_alter];
                    static_archetype->gfxstate.bounding_radii.data[entityid] = 2.f;
                } else {
                    printf("njin::levelparse::unknown type found\n");
                }
                bstrListDestroy(linechunks);
            }
        } else {
            printf("njin::unable to split file from '\n'\n");
        }
        bstrListDestroy(lines);
    } else {
        printf("njin::unable to read file %s \n", filename);
    }
    printTimingEnd("build level");
}

void resourceLoad(GameMemory *memory) {
    // load skeletal meshes
    // note(ibrahim): the fragility of the animation system is starting to rear its ugly head...
    // since we are using assimp, the logic doesn't really pick up all the bones in `meshSkinSetupRender()`
    // but the animation system does `animationInitialize()` picks up all the bones...
    // we'll just use that for now, which creates a dependency on actually having an animation per skinned mesh
    // we should completely re-implement the animation system in a custom format or debug the current one
    // setup GPU data
    // extract animation information with complete boneinfomap
    printTimingStart();
    // modelSkinLoad(&memory->permanent, &ModelSkinDataArray[resource_meshskin_goat], "resources/anim/charac.fbx");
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


    // load static meshes
    printTimingStart();
    // i32 m[] = {resource_mesh_circle, resource_mesh_box, resource_mesh_wall, resource_mesh_pig, resource_mesh_crag};
    // MeshDataArray[resource_mesh_pig] = MeshDataInitialize(pig);
    // MeshDataArray[resource_mesh_crag] = MeshDataInitialize(crag);
    // MeshDataArray[resource_mesh_column] = MeshDataInitialize(column);
    MeshDataArray[resource_mesh_circle] = MeshDataInitialize(circle);
    MeshDataArray[resource_mesh_box] = MeshDataInitialize(box);
    MeshDataArray[resource_mesh_square] = MeshDataInitialize(square);
    MeshDataArray[resource_mesh_wall] = MeshDataInitialize(wall);
    MeshDataArray[resource_mesh_ground] = MeshDataInitialize(ground);
    MeshDataArray[resource_mesh_angel] = MeshDataInitialize(angel);
    MeshDataArray[resource_mesh_sprite] = MeshDataInitialize(sprite);
    MeshDataArray[resource_mesh_slash] = MeshDataInitialize(slash);
    MeshDataArray[resource_mesh_slashf] = MeshDataInitialize(slashf);
    MeshDataArray[resource_mesh_slashp] = MeshDataInitialize(slashp);
    MeshDataArray[resource_mesh_slasht] = MeshDataInitialize(slasht);
    MeshDataArray[resource_mesh_slashu] = MeshDataInitialize(slashu);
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

    // $textures(load)
    printTimingStart();
    njinTexture texture = {};
    textureProcess(&texture, "resources/enemy_diffuse_128.jpg", &TexDataArray[resource_tex_GanfaulDiff]);
    textureProcess(&texture, "resources/hero_diffuse_128.jpg", &TexDataArray[resource_tex_GanfaulHumanDiff]);
    textureProcess(&texture, "resources/Ganfaul_specular_256.jpg", &TexDataArray[resource_tex_GanfaulSpec]);
    textureProcess(&texture, "resources/stone_desat_128.jpg", &TexDataArray[resource_tex_stone]);
    textureProcess(&texture, "resources/white.jpg", &TexDataArray[resource_tex_white]);
    textureProcess(&texture, "resources/grey.jpg", &TexDataArray[resource_tex_grey]);
    textureProcess(&texture, "resources/black.jpg", &TexDataArray[resource_tex_black]);
    textureProcess(&texture, "resources/blueish.jpg", &TexDataArray[resource_tex_blueish]);
    textureProcess(&texture, "resources/blue.jpg", &TexDataArray[resource_tex_blue]);
    textureProcess(&texture, "resources/precast_stone.jpg", &TexDataArray[resource_tex_checkerfloor]);
    textureProcess(&texture, "resources/checker.jpg", &TexDataArray[resource_tex_checker]);
    textureProcess(&texture, "resources/checkerfloorSpec.jpg", &TexDataArray[resource_tex_checkerSpec]);
    textureProcess(&texture, "resources/angel_diffuse_128.jpg", &TexDataArray[resource_tex_angel]);
    textureProcess(&texture, "resources/angel_specular_128.jpg", &TexDataArray[resource_tex_angelSpec]);
    textureProcess(&texture, "resources/button_trait.jpg", &TexDataArray[resource_gui_button_trait]);
    textureProcess(&texture, "resources/button_attack.jpg", &TexDataArray[resource_gui_button_attack]);
    textureProcess(&texture, "resources/button_power.jpg", &TexDataArray[resource_gui_button_power]);
    textureProcess(&texture, "resources/button_special.jpg", &TexDataArray[resource_gui_button_special]);
    textureProcess(&texture, "resources/button_defense.jpg", &TexDataArray[resource_gui_button_defense]);
    textureProcess(&texture, "resources/button_ultimate.jpg", &TexDataArray[resource_gui_button_ultimate]);
    textureProcess(&texture, "resources/button_Blink_29_icon.jpg", &TexDataArray[resource_gui_button_dash]);
    textureProcess(&texture, "resources/button_Degen_Aura_icon.jpg", &TexDataArray[resource_gui_button_interact]);
    textureProcess(&texture, "resources/button_Dark_Pact_icon.jpg", &TexDataArray[resource_tex_squabDiff]);
    textureProcess(&texture, "resources/angel_diffuse_alter_1024.jpg", &TexDataArray[resource_tex_angel_alter]);
    // textureProcess(&texture, "resources/lucie-travaux-alpha-texture.png", &TexDataArray[resource_tex_slash]);
    // textureProcess(&texture, "resources/fx_sprite_shockwave.png", &TexDataArray[resource_tex_fx_sprite_shockwave]);
    textureCook(&texture, "resources/fx_sprite_shockwave.png");
    textureLoadPNG(&texture, "resources/fx_sprite_shockwave.png", &TexDataArray[resource_tex_fx_sprite_shockwave]);
    textureCook(&texture, "resources/lucie-travaux-alpha-texture.png");
    textureLoadPNG(&texture, "resources/lucie-travaux-alpha-texture.png", &TexDataArray[resource_tex_slash]);
    textureCook(&texture, "resources/NeoColor.png");
    textureLoadPNG(&texture, "resources/NeoColor.png", &TexDataArray[resource_tex_neo]);
    textureCook(&texture, "resources/Guts.png");
    textureLoadPNG(&texture, "resources/Guts.png", &TexDataArray[resource_tex_guts]);
    printTimingEnd("textures");

    // $shaders
    printTimingStart();
    shaderCreate(&ShaderDataArray[resource_shader_gui].id, "resources/gui.vert.glsl", "resources/gui.frag.glsl");
    ShaderDataArray[resource_shader_gui].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_gui].name = "gui";
    shaderCreate(&ShaderDataArray[resource_shader_action].id, "resources/gui.vert.glsl", "resources/action.frag.glsl");
    ShaderDataArray[resource_shader_action].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_action].name = "action";
    shaderCreate(&ShaderDataArray[resource_shader_unlit].id, "resources/mesh.vert.glsl", "resources/unlit.frag.glsl");
    ShaderDataArray[resource_shader_unlit].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_unlit].name = "unlit";
    shaderCreate(&ShaderDataArray[resource_shader_light].id, "resources/mesh.vert.glsl", "resources/light.frag.glsl");
    ShaderDataArray[resource_shader_light].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_light].name = "light";
    shaderCreate(&ShaderDataArray[resource_shader_skin].id, "resources/skin.vert.glsl", "resources/light_mix.frag.glsl");
    ShaderDataArray[resource_shader_skin].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_skin].name = "skin";
    // shaderCreate(&ShaderDataArray[resource_shader_skin_lambert].id, "resources/skin.vert.glsl", "resources/light_mix.frag.glsl");
    // ShaderDataArray[resource_shader_skin_lambert].uniforms = *Map_i32_create(&memory->permanent);
    // ShaderDataArray[resource_shader_skin_lambert].name = "skin";
    shaderCreate(&ShaderDataArray[resource_shader_skinunlit].id, "resources/skin.vert.glsl", "resources/unlit.frag.glsl");
    ShaderDataArray[resource_shader_skinunlit].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_skinunlit].name = "skin";
    shaderCreate(&ShaderDataArray[resource_shader_fx_sprite].id, "resources/mesh.vert.glsl", "resources/fx_sprite.frag.glsl");
    ShaderDataArray[resource_shader_fx_sprite].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_fx_sprite].name = "fx_sprite";
    shaderCreate(&ShaderDataArray[resource_shader_fx_slash].id, "resources/mesh.vert.glsl", "resources/fx_slash.frag.glsl");
    ShaderDataArray[resource_shader_fx_slash].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_fx_slash].name = "fx_slash";
    shaderCreate(&ShaderDataArray[resource_shader_fs_triangle].id, "resources/fs_triangle.vert.glsl", "resources/sobel.frag.glsl");
    ShaderDataArray[resource_shader_fs_triangle].uniforms = *Map_i32_create(&memory->permanent);
    ShaderDataArray[resource_shader_fs_triangle].name = "fs_triangle";
    // texture units config
    glUseProgram(ShaderDataArray[resource_shader_unlit].id);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_unlit], "uTexture"), 0);
    glUseProgram(ShaderDataArray[resource_shader_light].id);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "material.diffusemap"), 0);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "material.specularmap"), 1);
    glUseProgram(ShaderDataArray[resource_shader_skin].id);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.diffusemap"), 0);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.specularmap"), 1);
    printTimingEnd("shaders");

    // skin geometry accessor allocation
    finalbonesmatricesaccessor = bfromcstralloc(128, "");
    emptystring = bfromcstr("");

}

void enemyInitializeEntities() {
    for (i32 entity_index = 1; entity_index < dynamic_archetype->entity_data.entity_border; ++entity_index) {
        dynamic_archetype->gamestate.scales.data[entity_index] = (vec3s){.5f, .5f, .5f};
        dynamic_archetype->gamestate.speeds.data[entity_index] = 1.f;
        dynamic_archetype->gamestate.shapes.data[entity_index] = shape_circle;
        dynamic_archetype->dbgstate.vaos.data[entity_index] = MeshDataArray[resource_mesh_circle].vao;
        dynamic_archetype->dbgstate.idxcounts.data[entity_index] = MeshDataArray[resource_mesh_circle].indices_count;
        dynamic_archetype->dbgstate.shaderPrograms.data[entity_index] = ShaderDataArray[resource_shader_unlit]; 
        dynamic_archetype->dbgstate.textures.data[entity_index] = TexDataArray[resource_tex_white]; 
        dynamic_archetype->gfxskinstate.modelskins.data[entity_index] = ModelSkinDataArray[resource_meshskin_d]; 
        dynamic_archetype->gfxskinstate.skinnedmeshid.data[entity_index] = resource_meshskin_d;
        dynamic_archetype->gfxskinstate.shaderPrograms.data[entity_index] = ShaderDataArray[resource_shader_light]; 
        dynamic_archetype->gfxskinstate.textures.data[entity_index] = TexDataArray[resource_tex_blueish]; 
        dynamic_archetype->attribstate.health.data[entity_index] = 100.f; 
        dynamic_archetype->attribstate.maxhealth.data[entity_index] = 100.f; 
        dynamic_archetype->attribstate.damage.data[entity_index] = 10.f; 
        dynamic_archetype->attribstate.alive.data[entity_index] = true; 
        dynamic_archetype->actionstate.actionactuated.data[entity_index] = false; 
        dynamic_archetype->actionstate.actionstimulus.data[entity_index] = false;
        dynamic_archetype->actionstate.actioninflight.data[entity_index] = false;
        dynamic_archetype->actionstate.actiontime.data[entity_index] = 0.f; 
        dynamic_archetype->actionstate.actionreset.data[entity_index] = animationGetFrames(&AnimationDataArray[resource_anim_main]) * .5f; 
        dynamic_archetype->actionstate.animationtime.data[entity_index] = 0.f; 
        dynamic_archetype->actionstate.animationreset.data[entity_index] = animationGetFrames(&AnimationDataArray[resource_anim_main]);
        dynamic_archetype->actionstate.canmove.data[entity_index] = false;
        dynamic_archetype->actionstate.animstateinitialized.data[entity_index] = StateIdle;
        dynamic_archetype->actionstate.animstates.data[entity_index] = StateIdle;
        // dynamic_archetype->actionstate.animators.data[entity_index] = animatorInitialize(&memory->permanent, &AnimationDataArray[resource_anim_idle]);
        dynamic_archetype->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionMain] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_power], false, false, DamagePierce);
        dynamic_archetype->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionSpecial] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        dynamic_archetype->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionDefense] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        dynamic_archetype->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionDash] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        dynamic_archetype->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionPower] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        dynamic_archetype->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionTrait] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        dynamic_archetype->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionUltimate] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
        dynamic_archetype->actionstate.actionstatepayloads.data[entity_index].actionstatefragments.data[ActionInteract] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
    }
}

void enemyInitializeEntitiesFromFile() {
    // printTimingStart();
    const char *filename = level_enemy_name;
    FILE *fileinput;
    struct bstrList *lines;
    bstring buffer;
    if (NULL != (fileinput = fopen(filename, "r"))) {
        buffer = bread((bNread) fread, fileinput);
        fclose(fileinput);
        if (NULL != (lines = bsplit(buffer, '\n'))) {
            for (i32 i = 0; i < lines->qty - 1; ++i) { // -1 coz extra line
                // printf("line = %s\n", bdata(lines->entry[i]));
                struct bstrList *linechunks = bsplit(lines->entry[i], ',');
                // printf("\tlinechunk[0] = %s\n", bdata(linechunks->entry[0]));
                // printf("\tlinechunk[1] = %s\n", bdata(linechunks->entry[1]));
                // printf("\tlinechunk[2] = %s\n", bdata(linechunks->entry[2]));
                // printf("\tlinechunk[3] = %s\n", bdata(linechunks->entry[3]));
                char *endptr = "";
                char *name = bdata(linechunks->entry[0]);
                float x = strtof(bdata(linechunks->entry[1]), &endptr);
                float y = strtof(bdata(linechunks->entry[2]), &endptr);
                float z = strtof(bdata(linechunks->entry[3]), &endptr);
                i32 g = atoi(bdata(linechunks->entry[4]));
                // printf("\tx = %f\n", x);
                // printf("\ty = %f\n", y);
                // printf("\tz = %f\n", z);
                if (strcmp(name, "enemy") == 0) {
                    // i32 entityid = entityDataAdd(&ground_archetype->entity_data); 
                    dynamic_archetype->gamestate.positions.data[i+1] = (vec3s){x, y, z};
                    // printf("entityid = %d\n", entityid);
                } else if (strcmp(name, "wall") == 0) {
                } else if (strcmp(name, "angel") == 0) {
                } else {
                    printf("njin::levelenemyparse::unknown type found\n");
                }
                bstrListDestroy(linechunks);
            }
        } else {
            printf("njin::unable to split file from '\n'\n");
        }
        bstrListDestroy(lines);
    } else {
        printf("njin::unable to read file %s \n", filename);
    }
    // printTimingEnd("build level");
}

void enemyInitializePositionRectangular() {
    f32 xpos[3] = {-2.f, 0.f, 4.f};
    f32 z = 2.f;
    for (i32 i = 1; i < dynamic_archetype->entity_data.entity_border; ++i) {
        // i32 EntityIndex = entityDataAdd(&dynamic_archetype->entity_data);
        dynamic_archetype->gamestate.positions.data[i] = (vec3s){xpos[i % 3], 0.f, z};
        if (i % 3 == 0) {
            z += 2.f;
        }
    }
}

void gamestateDynamicAllocate(Arena *arena) {
    i32 dynamic_archetype_alloc_max_capacity = 0;
    // ...
    const char *filename = level_enemy_name;
    FILE *fileinput;
    struct bstrList *lines;
    bstring buffer;
    if (NULL != (fileinput = fopen(filename, "r"))) {
        buffer = bread((bNread) fread, fileinput);
        fclose(fileinput);
        if (NULL != (lines = bsplit(buffer, '\n'))) {
            for (i32 i = 0; i < lines->qty - 1; ++i) {
                struct bstrList *linechunks = bsplit(lines->entry[i], ',');
                char *name = bdata(linechunks->entry[0]);
                if (strcmp(name, "enemy") == 0) {
                    dynamic_archetype_alloc_max_capacity += 1;
                } else if (strcmp(name, "enemytype0") == 0) { // unused
                    dynamic_archetype_alloc_max_capacity += 1;
                } else if (strcmp(name, "enemytype1") == 0) { // unused
                    dynamic_archetype_alloc_max_capacity += 1;
                } else {
                    printf("njin::levelparse::unknown type found\n");
                }
                bstrListDestroy(linechunks);
            }
            bstrListDestroy(lines);
        } else {
            printf("njin::unable to split file from '\n'\n");
        }
    } else {
        printf("njin::unable to read file %s \n", filename);
    }
    dynamic_archetype = dynamicArchetypeAlloc(arena, dynamic_archetype_alloc_max_capacity);
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_border; ++i) {
        dynamic_archetype->actionstate.animators.data[i] = animatorInitialize(arena, &AnimationDataArray[resource_anim_goat_idle]);
    }
    guibars_archetype = guibarsArchetypeAlloc(arena, dynamic_archetype_alloc_max_capacity);
    guibuttons_archetype = guibuttonsArchetypeAlloc(arena, ButtonCount); // max button count
    sprite_archetype = spriteArchetypeAlloc(arena, 1);
    slash_archetype = slashArchetypeAlloc(arena, dynamic_archetype_alloc_max_capacity);
}

void gamestateDynamicInitialize() {
    backgroundcolor = (vec3s) {.x = 0.f, .y = 0.f, .z = 0.f};

    guibuttons_archetype->entity_data.entity_length = 0;
    guibuttons_archetype->gui_buttons_state.textures.data[0] = TexDataArray[resource_gui_button_trait];
    guibuttons_archetype->gui_buttons_state.textures.data[1] = TexDataArray[resource_gui_button_attack];
    guibuttons_archetype->gui_buttons_state.textures.data[2] = TexDataArray[resource_gui_button_power];
    guibuttons_archetype->gui_buttons_state.textures.data[3] = TexDataArray[resource_gui_button_special];
    guibuttons_archetype->gui_buttons_state.textures.data[4] = TexDataArray[resource_gui_button_defense];
    guibuttons_archetype->gui_buttons_state.textures.data[5] = TexDataArray[resource_gui_button_ultimate];
    guibuttons_archetype->gui_buttons_state.textures.data[6] = TexDataArray[resource_gui_button_dash];
    guibuttons_archetype->gui_buttons_state.textures.data[7] = TexDataArray[resource_gui_button_interact];
    for (i32 i = 0; i < ButtonCount; ++i) {
        entityDataAdd(&guibuttons_archetype->entity_data);
    }

    sprite_archetype->entity_data.entity_length = 0;
    entityDataAdd(&sprite_archetype->entity_data);
    sprite_archetype->vaos.data[0] = MeshDataArray[resource_mesh_sprite].vao;
    sprite_archetype->idxcounts.data[0] = MeshDataArray[resource_mesh_sprite].indices_count;
    sprite_archetype->shaders.data[0] = ShaderDataArray[resource_shader_fx_sprite];
    sprite_archetype->textures.data[0] = TexDataArray[resource_tex_fx_sprite_shockwave];
    sprite_archetype->models.data[0] = glms_mat4_identity();

    slash_archetype->entity_data.entity_length = 0;
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_border; i++) {
        entityDataAdd(&slash_archetype->entity_data);
        if (i == 0) {
            setupAttackEffect(slash_archetype, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
        } else {
            setupAttackEffect(slash_archetype, i, resource_mesh_slashu, resource_shader_fx_slash, resource_tex_slash, slash_timing);
        }
    }

    // dynamic archetype entity id generate
    dynamic_archetype->entity_data.entity_length = 0;
    // Hero is Zero
    EntityHero = entityDataAdd(&dynamic_archetype->entity_data);

    // start from 1 coz player already acquired id above ^
    for (i32 i = 1; i < dynamic_archetype->entity_data.entity_border; ++i) { 
        i32 EntityIndex = entityDataAdd(&dynamic_archetype->entity_data);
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

    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_border; i++) {
        dynamic_archetype->actionstate.canmove.data[i] = true;
        dynamic_archetype->actionstate.canrotate.data[i] = true;
    }

    // hero
    // EntityHero = entityDataAdd(&dynamic_archetype->entity_data);
        dynamic_archetype->gamestate.positions.data[EntityHero] = (vec3s){0.f, 0.f, 0.f};
        dynamic_archetype->gamestate.scales.data[EntityHero] = (vec3s){.5f, .5f, .5f};
        // dynamic_archetype->gamestate.scales.data[EntityHero] = (vec3s){1.f, 1.f, 1.f};
        dynamic_archetype->gamestate.speeds.data[EntityHero] = 8.f;
        dynamic_archetype->gamestate.shapes.data[EntityHero] = shape_circle;
        dynamic_archetype->dbgstate.vaos.data[EntityHero] = MeshDataArray[resource_mesh_circle].vao;
        dynamic_archetype->dbgstate.idxcounts.data[EntityHero] = MeshDataArray[resource_mesh_circle].indices_count;
        dynamic_archetype->dbgstate.shaderPrograms.data[EntityHero] = ShaderDataArray[resource_shader_unlit];
        dynamic_archetype->dbgstate.textures.data[EntityHero] = TexDataArray[resource_tex_white];

        dynamic_archetype->gfxskinstate.modelskins.data[EntityHero] = ModelSkinDataArray[resource_meshskin_goat];
        dynamic_archetype->gfxskinstate.skinnedmeshid.data[EntityHero] = resource_meshskin_goat;
        dynamic_archetype->gfxskinstate.shaderPrograms.data[EntityHero] = ShaderDataArray[resource_shader_light];
        dynamic_archetype->gfxskinstate.textures.data[EntityHero] = TexDataArray[resource_tex_guts];

        dynamic_archetype->attribstate.health.data[EntityHero] = 100.f;
        dynamic_archetype->attribstate.maxhealth.data[EntityHero] = 100.f;
        dynamic_archetype->attribstate.damage.data[EntityHero] = 20.f;
        dynamic_archetype->attribstate.alive.data[EntityHero] = true;

        dynamic_archetype->actionstate.actionmaincooldown.data[EntityHero] = 0.f;
        dynamic_archetype->actionstate.actionspecialcooldown.data[EntityHero] = 0.f;
        dynamic_archetype->actionstate.actiondefensecooldown.data[EntityHero] = 0.f;
        dynamic_archetype->actionstate.actiondashcooldown.data[EntityHero] = 0.f;
        dynamic_archetype->actionstate.actionpowercooldown.data[EntityHero] = 0.f;
        dynamic_archetype->actionstate.actiontraitcooldown.data[EntityHero] = 0.f;
        dynamic_archetype->actionstate.actionultimatecooldown.data[EntityHero] = 0.f;
        dynamic_archetype->actionstate.actioninteractcooldown.data[EntityHero] = 0.f;

        dynamic_archetype->actionstate.actionactuated.data[EntityHero] = false;
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = false;
        dynamic_archetype->actionstate.actioninflight.data[EntityHero] = false;
        dynamic_archetype->actionstate.actiontime.data[EntityHero] = 0.f;
        dynamic_archetype->actionstate.actionreset.data[EntityHero] = animationGetFrames(&AnimationDataArray[resource_anim_goat_main]) * .5f;
        dynamic_archetype->actionstate.animationtime.data[EntityHero] = 0.f;
        dynamic_archetype->actionstate.animationreset.data[EntityHero] = animationGetFrames(&AnimationDataArray[resource_anim_goat_main]);
        dynamic_archetype->actionstate.canmove.data[EntityHero] = false;
        dynamic_archetype->actionstate.animstateinitialized.data[EntityHero] = StateIdle;
        dynamic_archetype->actionstate.animstates.data[EntityHero] = StateIdle;
        // dynamic_archetype->actionstate.animators.data[EntityHero] = animatorInitialize(&memory->permanent, &AnimationDataArray[resource_anim_goat_idle]);
        dynamic_archetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionMain] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_main], false, false, DamageCleave);
        dynamic_archetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionSpecial] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_magic], false, false, DamageCleave);
        dynamic_archetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionDefense] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_shout], false, false, DamageCleave);
        dynamic_archetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionDash] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_dash], false, false, DamageNone);
        dynamic_archetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionPower] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_power], false, false, DamageCleave);
        dynamic_archetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionTrait] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_trait], false, false, DamageRadial);
        dynamic_archetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionUltimate] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_ultimate], false, false, DamageRadial);
        dynamic_archetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionInteract] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_goat_interact], false, false, DamageNone);

    printTimingStart();
    enemyInitializeEntities();
    // enemyInitializePositionRectangular();
    enemyInitializeEntitiesFromFile();
    // cache initial positions
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        dynamic_archetype_initial_positions[i] = dynamic_archetype->gamestate.positions.data[i];
    }
    printTimingEnd("config entities");


    light_sun = (vec3s) {0.3f, -1.0f, -0.3f};
    light_sun_amb = (vec3s) {0.6f, 0.6f, 0.6f}; light_sun_amb = glms_vec3_scale(light_sun_amb, 0.5f);
    light_sun_dif = (vec3s) {1.0f, 1.0f, 1.0f}; light_sun_dif = glms_vec3_scale(light_sun_dif, 0.75f);
    // light_sun_dif = (vec3s) {1.0f, 0.9f, 0.6f}; light_sun_dif = glms_vec3_scale(light_sun_dif, 0.75f);
    light_sun_spc = (vec3s) {0.6f, 0.6f, 0.6f}; // light_sun_spc = glms_vec3_scale(light_sun_spc, 0.00f);

    light_archetype->entity_data.entity_length = 0;
    light_pt_pos0 = (vec3s) {4.f, 3.f, 4.f};
    EntityLights[0] = gfxStateInit(&light_archetype->entity_data, &light_archetype->gfxstate, light_pt_pos0, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    light_pt_pos1 = (vec3s) {-4.f, 3.f, 4.f};
    EntityLights[1] = gfxStateInit(&light_archetype->entity_data, &light_archetype->gfxstate, light_pt_pos1, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    light_pt_pos2 = (vec3s) {1.f, 3.f, -1.f};
    EntityLights[2] = gfxStateInit(&light_archetype->entity_data, &light_archetype->gfxstate, light_pt_pos2, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);
    light_pt_pos3 = (vec3s) {-1.f, 3.f, -1.f};
    EntityLights[3] = gfxStateInit(&light_archetype->entity_data, &light_archetype->gfxstate, light_pt_pos3, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, 1.f, resource_mesh_box, resource_shader_unlit, resource_tex_white);


    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        dynamic_archetype->gfxskinstate.models.data[i] = glms_mat4_identity();
    }
    for (i32 i = 0; i < static_archetype->entity_data.entity_length; ++i) {
        static_archetype->gfxstate.models.data[i] = glms_mat4_identity();
    }
    for (i32 i = 0; i < guibars_archetype->entity_data.entity_length; ++i) {
        guibars_archetype->guibarsstate.models.data[i] = glms_mat4_identity();
    }
    for (i32 i = 0; i < ButtonCount; ++i) {
        guibuttons_archetype->gui_buttons_state.models.data[i] = glms_mat4_identity();
    }

    // MVP
    view = glms_mat4_identity();
    proj = glms_mat4_identity();

    guiview = glms_mat4_identity();
    guiproj = glms_mat4_identity();
    guimodel = glms_mat4_identity();

    guibars_archetype->entity_data.entity_length = dynamic_archetype->entity_data.entity_border;

    // gridUpdateEntities(dynamic_archetype, gridcellsize);
    // MapIterator_Array_i32 griditerator = MapIterator_Array_i32_create(grid);
    // while (MapIterator_Array_i32_next(&griditerator)) {
    //     const char *name = griditerator.key;
    //     i32 *data = griditerator.val.data;
    //     u64 border = griditerator.val.border;
    //     u64 id = griditerator.val.length;
    //     printf("arr = %p, %llu, %llu\n", data, border, id);
    // }

    // printf("njin::dynamic_archetype.entity_length = %d\n", dynamic_archetype->entity_data.entity_length);
    // printf("njin::static_archetype.entity_length = %d\n", static_archetype->entity_data.entity_length);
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
        resourceLoad(memory);
        gameStateStaticAllocate(&memory->permanent);
        gamestateStaticInitialize();
        gamestateDynamicAllocate(&memory->permanent);
        gamestateDynamicInitialize();
#ifdef MRT
        createSceneFBO(&game_framebuffer_payload->fbo, &game_framebuffer_payload->color_tex, &game_framebuffer_payload->normal_tex, &game_framebuffer_payload->depth_tex, gameviewport.width, gameviewport.height);
        glGenVertexArrays(1, &game_framebuffer_payload->fsVAO);
#endif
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
    dynamic_archetype->gamestate.velocities.data[EntityHero].x = 0.f;
    dynamic_archetype->gamestate.velocities.data[EntityHero].z = 0.f;
    const f32 speed = dynamic_archetype->gamestate.speeds.data[EntityHero];
    // controllerindex[0] is keyboard, 1..4 is controllers
    for (i32 controllerindex = 1; controllerindex < sizeofarray(input->Controllers); ++controllerindex) {
        if (input->Controllers[controllerindex].IsAnalogue && input->Controllers[controllerindex].IsConnected) {
            // attackstimulus[EntityHero] = input->Controllers[controllerindex].RightShoulder.EndedDown;
            vec3s rotated_input = (vec3s){input->Controllers[controllerindex].StickAverage.x, 0.f, input->Controllers[controllerindex].StickAverage.z};
            // log("{%f, %f, %f}", rotated_input.x, rotated_input.y, rotated_input.z);
            rotated_input.z *= -1.f;
            rotated_input = glms_vec3_rotate(rotated_input, glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
            // dynamic_archetype->gamestate.velocities.data[EntityHero].x = input->Controllers[controllerindex].StickAverage.x * speed;
            // dynamic_archetype->gamestate.velocities.data[EntityHero].z = input->Controllers[controllerindex].StickAverage.z * speed;
            dynamic_archetype->gamestate.velocities.data[EntityHero].x = rotated_input.x * speed * gameclocks.deltatime;
            dynamic_archetype->gamestate.velocities.data[EntityHero].z = rotated_input.z * speed * gameclocks.deltatime;
        }
    }
    // this would have to be remapped to WASD if different buttons are to be used on the controller
    if (input->Controllers[0].Left.EndedDown) {
        dynamic_archetype->gamestate.velocities.data[EntityHero].x = -speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Right.EndedDown) {
        dynamic_archetype->gamestate.velocities.data[EntityHero].x = speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Up.EndedDown) {
        dynamic_archetype->gamestate.velocities.data[EntityHero].z = -speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Down.EndedDown) {
        dynamic_archetype->gamestate.velocities.data[EntityHero].z = speed * gameclocks.deltatime;
    }
    // BUG: fix this to work with controller, maybe switch between kb/ctrlr mode or just make two separate modes that we switch between
    // dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = input->Controllers[0].RightShoulder.EndedDown;

    dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionNone;
    // mouse
    if (input->MouseButtons[mouse_left].EndedDown) {
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionMain;
    }
    if (input->MouseButtons[mouse_right].EndedDown) {
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionPower;
    }
    // keyboard/controller
    if (AllInputControllersKeyBoolTest(RightShoulder)) { // R
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionUltimate;
    } 
    if (AllInputControllersKeyBoolTest(LeftShoulder)) { // Q
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionTrait;
    } 
    if (AllInputControllersKeyBoolTest(A)) { // Space
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionDash;
    } 
    if (AllInputControllersKeyBoolTest(B)) { // LShift
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionDefense;
    } 
    if (AllInputControllersKeyBoolTest(X)) { // LeftClick
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionMain;
    } 
    if (AllInputControllersKeyBoolTest(Y)) { // E
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionSpecial;
    } 
    if (AllInputControllersKeyBoolTest(Back)) {
        gamestateDynamicInitialize();
    }
    if (AllInputControllersKeyAnalogueTest(LeftTrigger)) {
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionInteract;
    }
    if (AllInputControllersKeyAnalogueTest(RightTrigger)) {
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionPower;
    }
    // if (last_stimulus == dynamic_archetype->actionstate.actionstimulus.data[EntityHero]) {
    if (last_stimulus != ActionNone) {
        // printf("proc'd stimulus\n");
        dynamic_archetype->actionstate.actionstimulus.data[EntityHero] = ActionNone;
        // if (down_time >= 0.f) {
        //     dynamic_archetype->actionstate.actionstates.data[EntityHero] = ActionNone;
        // }
    }
    // down_time -= gameclocks.fixedtimestep;

    // log(gamelog, "LeftTrigger = %d\n", input->Controllers[0].LeftTrigger);
    // log(gamelog, "RightTrigger = %d\n", input->Controllers[0].RightTrigger);
    // in case of keyboard input for movement
    if (glms_vec3_norm(dynamic_archetype->gamestate.velocities.data[EntityHero]) > 0.f && (input->Controllers[0].Left.EndedDown || input->Controllers[0].Right.EndedDown || input->Controllers[0].Up.EndedDown || input->Controllers[0].Down.EndedDown)) {
        dynamic_archetype->gamestate.velocities.data[EntityHero] = glms_vec3_rotate(dynamic_archetype->gamestate.velocities.data[EntityHero], glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
    }
    // log("%f, %f, %f", dynamic_archetype->gamestate.velocities.data[0].x, dynamic_archetype->gamestate.velocities.data[0].y, dynamic_archetype->gamestate.velocities.data[0].z);

    //--------------------------------------------------------------------------------------------------- 
    // $update
    //--------------------------------------------------------------------------------------------------- 
    // $ai
    //---------------------------------------------------------------------------------------------------
    //// // result = amplitude * sin(period * (x + phase)) + vertical
    //// f32 period = (2.f * Pi) / 8;
    //// f32 result = sin(gameclocks.timeelapsed * 0.001 * period) * dynamic_archetype->gamestate.speeds.data[EntityEnemy0] * gameclocks.deltatime;
    //// dynamic_archetype->gamestate.velocities.data[EntityEnemy0].x = result;
    //// // printf("result = %f\n", result);
    //// // printf("timeel= %llu\n", gameclocks.timeelapsed);
    //// // printf("EntityHero vel = {%f, %f, %f}\n", dynamic_archetype->gamestate.velocities.data[EntityHero].x, gamestate->velocities.data[EntityHero].y, gamestate->velocities.data[EntityHero].z);
    //// // rot += 0.1f;
    //// static f32 val;
    //// val += 1.0f;
    //// // dynamic_archetype->gamestate.rotations.data[EntityEnemy0].x = glm_rad(val);
    //// // dynamic_archetype->gamestate.rotations.data[EntityEnemy0].y = glm_rad(val);
    //// // dynamic_archetype->gamestate.rotations.data[EntityEnemy0].z = glm_rad(val);
    f32 const enemy_aggro_radius = 1000.f;
    f32 const enemy_attack_range = 2.f;
    f32 const enemy_return_satisfied_distance = 1.f;
    for (i32 i = 1; i < dynamic_archetype->entity_data.entity_length; ++i) {
        vec3s hero_pos = dynamic_archetype->gamestate.positions.data[EntityHero];
        vec3s enemy_pos = dynamic_archetype->gamestate.positions.data[i];
        vec3s enemy_to_hero = glms_vec3_sub(hero_pos, enemy_pos);
        f32 distance_enemy_to_hero = glms_vec3_norm(enemy_to_hero);
        if (distance_enemy_to_hero < enemy_aggro_radius) {
            vec3s enemy_to_hero_direction = glms_vec3_normalize(enemy_to_hero);
            dynamic_archetype->gamestate.velocities.data[i] = enemy_to_hero_direction;
            if (distance_enemy_to_hero < enemy_attack_range) {
                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionMain;
            } else {
                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionNone;
            }
        } else {
            vec3s enemy_to_initpos =glms_vec3_sub(dynamic_archetype_initial_positions[i], enemy_pos);
            if (glms_vec3_norm(enemy_to_initpos) < enemy_return_satisfied_distance) {
                dynamic_archetype->gamestate.velocities.data[i] = (vec3s){0.f};
            } else {
                vec3s enemy_to_initpos_dir = glms_vec3_normalize(enemy_to_initpos);
                dynamic_archetype->gamestate.velocities.data[i] = enemy_to_initpos_dir;
            }
        }
    }

    // dynamic_archetype->actionstate.actionstimulus.data[EntityEnemy2] = true;

    // $statemachine
    //---------------------------------------------------------------------------------------------------
    // log(gamelog, "animationduration[punch] %f", AnimationDataArray[resource_anim_main].duration);
    // log(gamelog, "animationduration[idle] %f", AnimationDataArray[resource_anim_idle].duration);
    // log(gamelog, "animationduration[shout] %f", animationShout->duration);
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        // $statmachineinputs
        f32 const speed = glms_vec3_norm(glms_vec3_normalize(dynamic_archetype->gamestate.velocities.data[i]));
        // log(gamelog, "speed[%d] = %f", i, speed);
        if (speed == 0.f && dynamic_archetype->actionstate.actioninflight.data[i] == ActionNone) {
            dynamic_archetype->actionstate.animstates.data[i] = StateIdle;
            dynamic_archetype->actionstate.actionstates.data[i] = ActionNone;
        }
        if (speed > 0.f && dynamic_archetype->actionstate.actioninflight.data[i] == ActionNone) {
            dynamic_archetype->actionstate.animstates.data[i] = StateRun;
            dynamic_archetype->actionstate.actionstates.data[i] = ActionNone;
        }
        // dynamic_archetype->actionstate.animstates.data[i] = StateAction;
        // dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
        switch (dynamic_archetype->actionstate.actionstimulus.data[i]) {
            case ActionMain: {
                if (dynamic_archetype->actionstate.actionmaincooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                    dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionSpecial: {
                if (dynamic_archetype->actionstate.actionspecialcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                    dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionDefense: {
                if (dynamic_archetype->actionstate.actiondefensecooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                    dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionDash: {
                if (dynamic_archetype->actionstate.actiondashcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                    dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionPower: {
                if (dynamic_archetype->actionstate.actionpowercooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                    dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionTrait: {
                if (dynamic_archetype->actionstate.actiontraitcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                    dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionInteract: {
                if (dynamic_archetype->actionstate.actioninteractcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                    dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                }
            } break;
            case ActionUltimate: {
                if (dynamic_archetype->actionstate.actionultimatecooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animstates.data[i] = StateAction;
                    dynamic_archetype->actionstate.actionstates.data[i] = dynamic_archetype->actionstate.actionstimulus.data[i];
                }
            } break;
            default: {
            } break;
        }
        // $animationstatmachine
        switch (dynamic_archetype->actionstate.animstates.data[i]) {
            case StateIdle: {
                if (dynamic_archetype->actionstate.animstateinitialized.data[i] != StateIdle) {
                    dynamic_archetype->actionstate.animstateinitialized.data[i] = StateIdle;
                    dynamic_archetype->actionstate.animators.data[i].currentanimation = &AnimationDataArray[resource_anim_goat_idle];
                    dynamic_archetype->actionstate.animators.data[i].currentanimationtime = AnimationDataArray[resource_anim_goat_idle].duration;
                }
                dynamic_archetype->actionstate.canmove.data[i] = true;
                dynamic_archetype->actionstate.canrotate.data[i] = true;
                // log("[%d]state:idle          ", i);
            } break;
            case StateRun: {
                if (dynamic_archetype->actionstate.animstateinitialized.data[i] != StateRun) {
                    dynamic_archetype->actionstate.animstateinitialized.data[i] = StateRun;
                    dynamic_archetype->actionstate.animators.data[i].currentanimation = &AnimationDataArray[resource_anim_goat_run];
                    dynamic_archetype->actionstate.animators.data[i].currentanimationtime = AnimationDataArray[resource_anim_goat_run].duration;
                }
                dynamic_archetype->actionstate.canmove.data[i] = true;
                dynamic_archetype->actionstate.canrotate.data[i] = true;
                // log("[%d]state:run           ", i);
           } break;
            case StateAction: {
                if (dynamic_archetype->actionstate.animstateinitialized.data[i] != StateAction) {
                    dynamic_archetype->actionstate.animstateinitialized.data[i] = StateAction;
                    switch (dynamic_archetype->actionstate.actionstimulus.data[i]) {
                        case ActionMain: {
                            if (dynamic_archetype->actionstate.actionmaincooldown.data[i] <= 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionMain;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionMain);
                                dynamic_archetype->actionstate.actionmaincooldown.data[i] = gpubuffer_buttons_max_state[ButtonAttack];
                                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionNone;
                                if (i == 0) {
                                    setupAttackEffect(slash_archetype, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
                                } else {
                                    setupAttackEffect(slash_archetype, i, resource_mesh_slashp, resource_shader_fx_slash, resource_tex_slash, slashu_timing);
                                }
                                // setupAttackEffect(slash_archetype, i, resource_mesh_slash, resource_shader_fx_slash, resource_tex_slash, slash_timing);
                                slash_archetype->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionMain: %d proc", dynamic_archetype->actionstate.actionstates.data[EntityHero]);
                                // note(ibrahim): speed = 0 in case action needs to stop pushing
                                // dynamic_archetype->gamestate.speeds.data[i] = 0.f;
                            }
                            // dynamic_archetype->actionstate.actionstates.data[i] = ActionMain;
                            // actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionMain);
                            // log("[%d]actionstate:actionprimary ", i);
                        } break;
                        case ActionSpecial: {
                            if (dynamic_archetype->actionstate.actionspecialcooldown.data[i] <= 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionSpecial;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionSpecial);
                                dynamic_archetype->actionstate.actionspecialcooldown.data[i] = gpubuffer_buttons_max_state[ButtonSpecial];
                                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionNone;
                                // log(gamelog, "EntityHero: ActionSpecial: %d proc", dynamic_archetype->actionstate.actionstates.data[EntityHero]);
                            }
                            // dynamic_archetype->actionstate.actionstates.data[i] = ActionSpecial;
                            // actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionSpecial);
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDefense: {
                            if (dynamic_archetype->actionstate.actiondefensecooldown.data[i] <= 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionDefense;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionDefense);
                                dynamic_archetype->actionstate.actiondefensecooldown.data[i] = gpubuffer_buttons_max_state[ButtonDefense];
                                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionNone;
                                setupAttackEffect(slash_archetype, i, resource_mesh_slashf, resource_shader_fx_slash, resource_tex_slash, slashf_timing);
                                slash_archetype->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionDefense: %d proc", dynamic_archetype->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDash: {
                            if (dynamic_archetype->actionstate.actiondashcooldown.data[i] <= 0.f) {
                                // printf("I just executed actiondashcooldown!");
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionDash;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionDash);
                                dynamic_archetype->actionstate.actiondashcooldown.data[i] = gpubuffer_buttons_max_state[ButtonDash];
                                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionNone;
                                // log(gamelog, "EntityHero: ActionDash: %d proc", dynamic_archetype->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionPower: {
                            if (dynamic_archetype->actionstate.actionpowercooldown.data[i] <= 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionPower;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionPower);
                                dynamic_archetype->actionstate.actionpowercooldown.data[i] = gpubuffer_buttons_max_state[ButtonPower];
                                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionNone;
                                setupAttackEffect(slash_archetype, i, resource_mesh_slashp, resource_shader_fx_slash, resource_tex_slash, slashp_timing);
                                slash_archetype->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionPower: %d proc", dynamic_archetype->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionTrait: {
                            if (dynamic_archetype->actionstate.actiontraitcooldown.data[i] <= 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionTrait;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionTrait);
                                dynamic_archetype->actionstate.actiontraitcooldown.data[i] = gpubuffer_buttons_max_state[ButtonTrait];
                                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionNone;
                                sprite_archetype->is_active.data[i] = true;
                                setupAttackEffect(slash_archetype, i, resource_mesh_slasht, resource_shader_fx_slash, resource_tex_slash, slasht_timing);
                                slash_archetype->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionTrait: %d proc", dynamic_archetype->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionInteract: {
                            if (dynamic_archetype->actionstate.actioninteractcooldown.data[i] <= 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionInteract;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionInteract);
                                dynamic_archetype->actionstate.actioninteractcooldown.data[i] = 10.f;
                                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionNone;
                                // log(gamelog, "EntityHero: ActionInteract: %d proc", dynamic_archetype->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionUltimate: {
                            if (dynamic_archetype->actionstate.actionultimatecooldown.data[i] <= 0.f) {
                                dynamic_archetype->actionstate.actionstates.data[i] = ActionUltimate;
                                actionstateIntegrate(i, &dynamic_archetype->actionstate, ActionUltimate);
                                dynamic_archetype->actionstate.actionultimatecooldown.data[i] = gpubuffer_buttons_max_state[ButtonUltimate];
                                dynamic_archetype->actionstate.actionstimulus.data[i] = ActionNone;
                                setupAttackEffect(slash_archetype, i, resource_mesh_slashu, resource_shader_fx_slash, resource_tex_slash, slashu_timing);
                                slash_archetype->frame_elapsed_times.data[i] =  0.f;
                                // log(gamelog, "EntityHero: ActionUltimate: %d proc", dynamic_archetype->actionstate.actionstates.data[EntityHero]);
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionNone: {
                            dynamic_archetype->actionstate.actionstates.data[i] = ActionNone;
                            // warning! test this case
                            // dynamic_archetype->actionstate.actionstates.data[i] = ActionNone;
                            // log("[%d]actionstate:actionnone    ", i);
                        } break;
                        default: {
                        } break;
                    }
                }
                if (dynamic_archetype->actionstate.actionstates.data[i] != dynamic_archetype->actionstate.actionstimulus.data[i]) {
                    dynamic_archetype->actionstate.actioninflight.data[i] = dynamic_archetype->actionstate.actionstates.data[i];
                }
                // log(gamelog, "[%d]state:action        ", i);
            } break;
            default: {
            } break;
        }
    }
    // log actionstates
    log(gamelog, "[EntityHero]");
    log(gamelog, "actionstimulus: %d", dynamic_archetype->actionstate.actionstimulus.data[EntityHero]);
    log(gamelog, "actionstates: %d", dynamic_archetype->actionstate.actionstates.data[EntityHero]);
    log(gamelog, "actioninflight: %d", dynamic_archetype->actionstate.actioninflight.data[EntityHero]);
    log(gamelog, "actionactuated: %d", dynamic_archetype->actionstate.actionactuated.data[EntityHero]);
    log(gamelog, "animationtime: %f", dynamic_archetype->actionstate.animationtime.data[EntityHero]);
    log(gamelog, "animationreset: %f", dynamic_archetype->actionstate.animationreset.data[EntityHero]);
    log(gamelog, "actiontime: %f", dynamic_archetype->actionstate.actiontime.data[EntityHero]);
    log(gamelog, "actionreset: %f", dynamic_archetype->actionstate.actionreset.data[EntityHero]);
    log(gamelog, "currentanimationtime: %f", dynamic_archetype->actionstate.animators.data[EntityHero].currentanimationtime);
    log(gamelog, "+-------------------------+");

    // $advancetimers
    //---------------------------------------------------------------------------------------------------
    // for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
    //     if (dynamic_archetype->actionstate.actioninflight.data[i] > ActionNone) {
    //         dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
    //         dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
    //     }
    // }

    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        switch (dynamic_archetype->actionstate.actioninflight.data[i]) {
            case ActionNone: {
            } break;
            case ActionMain: {
                // if (dynamic_archetype->actionstate.actionmaincooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionSpecial: {
                // if (dynamic_archetype->actionstate.actionspecialcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionDefense: {
                // if (dynamic_archetype->actionstate.actiondefensecooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionDash: {
                // if (dynamic_archetype->actionstate.actiondashcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionPower: {
                // if (dynamic_archetype->actionstate.actionpowercooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionTrait: {
                // if (dynamic_archetype->actionstate.actiontraitcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionUltimate: {
                // if (dynamic_archetype->actionstate.actionultimatecooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionInteract: {
                // if (dynamic_archetype->actionstate.actioninteractcooldown.data[i] == 0.f) {
                    dynamic_archetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamic_archetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionCount: {
                __debugbreak();
            } break;
        }
    }
    // log cooldowns
    // log(gamelog, "state:action[%d]        ", dynamic_archetype->actionstate.actionstates.data[0]);
    // log(gamelog, "EntityHero: main = %f", dynamic_archetype->actionstate.actionmaincooldown.data[0]);
    // log(gamelog, "EntityHero: special = %f", dynamic_archetype->actionstate.actionspecialcooldown.data[0]);
    // log(gamelog, "EntityHero: defense = %f", dynamic_archetype->actionstate.actiondefensecooldown.data[0]);
    // log(gamelog, "EntityHero: dash = %f", dynamic_archetype->actionstate.actiondashcooldown.data[0]);
    // log(gamelog, "EntityHero: power = %f", dynamic_archetype->actionstate.actionpowercooldown.data[0]);
    // log(gamelog, "EntityHero: trait = %f", dynamic_archetype->actionstate.actiontraitcooldown.data[0]);
    // log(gamelog, "EntityHero: ultimate = %f", dynamic_archetype->actionstate.actionultimatecooldown.data[0]);
    // log(gamelog, "EntityHero: interact = %f", dynamic_archetype->actionstate.actioninteractcooldown.data[0]);
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        dynamic_archetype->actionstate.actionmaincooldown.data[i]  = glm_clamp(dynamic_archetype->actionstate.actionmaincooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonAttack]);
        dynamic_archetype->actionstate.actionspecialcooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actionspecialcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonSpecial]);
        dynamic_archetype->actionstate.actiondefensecooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actiondefensecooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDefense]);
        dynamic_archetype->actionstate.actiondashcooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actiondashcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDash]);
        dynamic_archetype->actionstate.actionpowercooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actionpowercooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonPower]);
        dynamic_archetype->actionstate.actiontraitcooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actiontraitcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonTrait]);
        dynamic_archetype->actionstate.actionultimatecooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actionultimatecooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonUltimate]);
        dynamic_archetype->actionstate.actioninteractcooldown.data[i] = glm_clamp(dynamic_archetype->actionstate.actioninteractcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonInteract]);
    }

    // $damage
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        if (dynamic_archetype->actionstate.actioninflight.data[i] > ActionNone) {
            damageProcessType(&memory->permanent, dynamic_archetype, i, dynamic_archetype->actionstate.actioninflight.data[i]);
        }
    }

    // if (dynamic_archetype->actionstate.actioninflight.data[EntityHero] == ActionMain) {
    //     printf("hero is action main\n");
    //     __debugbreak();
    // }

    // $reset
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        if (dynamic_archetype->actionstate.animationtime.data[i] >= dynamic_archetype->actionstate.animationreset.data[i]) {
            dynamic_archetype->actionstate.animationtime.data[i] = 0.f;
            dynamic_archetype->actionstate.actioninflight.data[i] = ActionNone;
            dynamic_archetype->actionstate.actiontime.data[i] = 0.f;
            dynamic_archetype->actionstate.actionactuated.data[i] = false;
            dynamic_archetype->actionstate.actionstimulus.data[i] = ActionNone;
            // sprite_archetype->is_active.data[i] = false;
            // down_time = 1.f;
        }

        f32 action_time = dynamic_archetype->actionstate.actiontime.data[i];
		f32 action_reset = dynamic_archetype->actionstate.actionreset.data[i];
        if ((dynamic_archetype->actionstate.actiontime.data[i] >= dynamic_archetype->actionstate.actionreset.data[i])) {
            dynamic_archetype->actionstate.actiontime.data[i] = 0.f;
            // dynamic_archetype->actionstate.actionactuated.data[i] = false;
        }
    }
    last_stimulus = dynamic_archetype->actionstate.actionstimulus.data[EntityHero];

    // $death
    //---------------------------------------------------------------------------------------------------
    // log("health[EntityHero] = %f", dynamic_archetype->attribstate.health.data[EntityHero]);
    // log("health[EntityEnemy0] = %f", dynamic_archetype->attribstate.health.data[1]);
    // log("health[EntityEnemy1] = %f", dynamic_archetype->attribstate.health.data[2]);
    // log("health[EntityEnemy2] = %f", dynamic_archetype->attribstate.health.data[3]);
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        // printf("health[%d] = %f\n", i, dynamic_archetype->attribstate.health.data[i]);
        if (dynamic_archetype->attribstate.health.data[i] == 0.f) {
            dynamic_archetype->gamestate.positions.data[i] = (vec3s){1000.f, 1000.f, 1000.f};
        }
    }

    // $integration
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        if (dynamic_archetype->actionstate.canmove.data[i]) {
            dynamic_archetype->gamestate.velocities.data[i] = glms_vec3_normalize(dynamic_archetype->gamestate.velocities.data[i]);
            // printf("delta = %f\n", gameclocks.deltatime);
            // printf("speed = %f\n", dynamic_archetype->gamestate.speeds.data[i]);
            // printf("speed x delta = %f\n", dynamic_archetype->gamestate.speeds.data[i] * gameclocks.deltatime);
            dynamic_archetype->gamestate.velocities.data[i] = glms_vec3_scale(dynamic_archetype->gamestate.velocities.data[i], dynamic_archetype->gamestate.speeds.data[i] * gameclocks.deltatime);
            dynamic_archetype->gamestate.positions.data[i] = glms_vec3_add(dynamic_archetype->gamestate.positions.data[i], dynamic_archetype->gamestate.velocities.data[i]);
        }
        if (dynamic_archetype->actionstate.canrotate.data[i]) {
            gameStateSetAngleToVelocity(&dynamic_archetype->gamestate, i);
        }
        if (dynamic_archetype->actionstate.actioninflight.data[i] == ActionDash) {
        }
    }

    // log(gamelog, "EntityHero velocity = %f, %f, %f", dynamic_archetype->gamestate.velocities.data[EntityHero].x, dynamic_archetype->gamestate.velocities.data[EntityHero].y, dynamic_archetype->gamestate.velocities.data[EntityHero].z);
    // log(gamelog, "EntityHero rotation = %f, %f, %f", dynamic_archetype->gamestate.rotations.data[EntityHero].x, dynamic_archetype->gamestate.rotations.data[EntityHero].y, dynamic_archetype->gamestate.rotations.data[EntityHero].z);
    if (dynamic_archetype->actionstate.actionstates.data[EntityHero] == ActionDash) {
        vec3s dash_direction_step = (vec3s){0.f, 0.f, 1.f};
        dash_direction_step = glms_vec3_rotate(dash_direction_step, dynamic_archetype->gamestate.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dash_direction_step = glms_vec3_normalize(dash_direction_step);
        dash_direction_step = glms_vec3_scale(dash_direction_step, gameclocks.deltatime * 15.f);
        dynamic_archetype->gamestate.positions.data[EntityHero] = glms_vec3_add(dynamic_archetype->gamestate.positions.data[EntityHero], dash_direction_step);
    }
    if (dynamic_archetype->actionstate.actionstates.data[EntityHero] == ActionSpecial) {
        vec3s dash_direction_step = (vec3s){0.f, 0.f, 1.f};
        dash_direction_step = glms_vec3_rotate(dash_direction_step, dynamic_archetype->gamestate.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dash_direction_step = glms_vec3_normalize(dash_direction_step);
        dash_direction_step = glms_vec3_scale(dash_direction_step, gameclocks.deltatime * 11.f);
        dynamic_archetype->gamestate.positions.data[EntityHero] = glms_vec3_add(dynamic_archetype->gamestate.positions.data[EntityHero], dash_direction_step);
    }
    // dynamic_archetype->gamestate.rotations.data[EntityHero].y;
    logTimingStart();
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        animatorUpdateAnimation(&memory->permanent, &dynamic_archetype->actionstate.animators.data[i], &ModelSkinDataArray[dynamic_archetype->gfxskinstate.skinnedmeshid.data[i]].meshes.data[0], gameclocks.deltatime);
    }
    logTimingEnd(gamelog, "animatorUpdateAnimation");

    // for (i32 i = 0; i < static_archetype->entity_data.entity_length; ++i) {
    //     static_archetype->gamestate.velocities.data[i] = glms_vec3_normalize(static_archetype->gamestate.velocities.data[i]);
    //     static_archetype->gamestate.velocities.data[i] = glms_vec3_scale(static_archetype->gamestate.velocities.data[i], static_archetype->gamestate.speeds.data[i] * gameclocks.deltatime);
    //     static_archetype->gamestate.positions.data[i] = glms_vec3_add(static_archetype->gamestate.positions.data[i], static_archetype->gamestate.velocities.data[i]);
    // }

    // $collisions
    //---------------------------------------------------------------------------------------------------
    const i32 max_pass_count = 3;
    for (i32 pass = 0; pass < max_pass_count; ++pass) {
        for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
            for (i32 j = 0; j < static_archetype->entity_data.entity_length; ++j) {
                collide(&dynamic_archetype->gamestate, i, &static_archetype->gamestate, j);
            }
        }
    }

#define BRUTEFORCE
#ifdef BRUTEFORCE
    logTimingStart();
    for (i32 pass = 0; pass < max_pass_count; ++pass) {
        for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
            for (i32 j = 0; j < dynamic_archetype->entity_data.entity_length; ++j) {
                collideCirclesSystem(&dynamic_archetype->gamestate, i, &dynamic_archetype->gamestate, j);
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
    //     gridUpdateEntities(dynamic_archetype, gridcellsize);
    //     isinitialized = true;
    // }
    // log("grid timer = %f", gridtimer);
    // if (gridtimer == 0.f) {
    //     gridUpdateEntities(dynamic_archetype, gridcellsize);
    // }

    logTimingStart();
    gridUpdateEntities(dynamic_archetype, gridcellsize);
    MapIterator_Array_i32 griditerator = MapIterator_Array_i32_create(grid);
    while (MapIterator_Array_i32_next(&griditerator)) {
        for (i32 pass = 0; pass < max_pass_count; ++pass) {
            for (i32 i = 0; i < griditerator.val.length; ++i) {
                for (i32 j = 0; j < griditerator.val.length; ++j) {
                    // printf("iter'd hash result = %llu\n", griditerator.val.length);
                    collideCirclesSystem(&dynamic_archetype->gamestate, i, &dynamic_archetype->gamestate, j);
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
    view = glms_translate(view, (vec3s){0.f, 0.f, -60.f});
    view = glms_rotate(view, glm_rad(45.f), (vec3s){1.f, 0.f, 0.f});
    view = glms_rotate(view, glm_rad(-45.f), (vec3s){0.f, 1.f, 0.f});
    view = glms_rotate(view, glm_rad(0.f), (vec3s){0.f, 0.f, 1.f});
    vec3s invpos = glms_vec3_scale(dynamic_archetype->gamestate.positions.data[EntityHero], -1.f);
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
        // vec3s enemypos = dynamic_archetype->gamestate.positions.data[1];
        //---------------------------------------------------------------------------------------------------
        guimodel = glms_mat4_identity();
        // guimodel = glms_translate(guimodel, (vec3s){-.8f, -.8f, 0.f});
        guimodel = glms_translate(guimodel, (vec3s){0.f, 0.f, 0.f});
        guimodel = glms_rotate_x(guimodel, 0.f);
        guimodel = glms_rotate_y(guimodel, 0.f);
        guimodel = glms_rotate_z(guimodel, 0.f);
        guimodel = glms_scale(guimodel, (vec3s){10.f, 10.f, 10.f});
        // f32 hpscale = (dynamic_archetype->attribstate.health.data[EntityHero] / 1000.f) * .1f;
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
    // glUniform1f(glGetUniformLocation(gamestate->shaderPrograms.data[EntityHero], "scl"), s);
    // // glUniform3f(glGetUniformLocation(gamestate->shaderPrograms.data[EntityHero], "inputPos"), input->MousePos.x, 0.f, 0.f);
    // // glUniform3f(glGetUniformLocation(gamestate->shaderPrograms.data[EntityHero], "inputPos"), 0.f, 0.f, 0.f);

    // $models
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        dynamic_archetype->gfxskinstate.models.data[i] = glms_mat4_identity();
        dynamic_archetype->gfxskinstate.models.data[i] = glms_translate(dynamic_archetype->gfxskinstate.models.data[i], dynamic_archetype->gamestate.positions.data[i]);
        dynamic_archetype->gfxskinstate.models.data[i] = glms_rotate_x(dynamic_archetype->gfxskinstate.models.data[i], dynamic_archetype->gamestate.rotations.data[i].x);
        dynamic_archetype->gfxskinstate.models.data[i] = glms_rotate_y(dynamic_archetype->gfxskinstate.models.data[i], dynamic_archetype->gamestate.rotations.data[i].y);
        dynamic_archetype->gfxskinstate.models.data[i] = glms_rotate_z(dynamic_archetype->gfxskinstate.models.data[i], dynamic_archetype->gamestate.rotations.data[i].z);
        // dynamic_archetype->gfxskinstate.models.data[i] = glms_scale(dynamic_archetype->gfxskinstate.models.data[i], dynamic_archetype->gamestate.scales.data[i]);
        dynamic_archetype->gfxskinstate.models.data[i] = glms_scale(dynamic_archetype->gfxskinstate.models.data[i], (vec3s){.01f, .01f, .01f});
    }
    for (i32 i = 0; i < guibars_archetype->entity_data.entity_length; ++i) {
        vec3s pos = dynamic_archetype->gamestate.positions.data[i];
        pos.y += 2.f;
        const f32 guiscalex = 0.5f;
        const f32 guiscaley = 0.05f;
        guibars_archetype->guibarsstate.models.data[i] = glms_mat4_identity();
        guibars_archetype->guibarsstate.models.data[i] = glms_translate(guibars_archetype->guibarsstate.models.data[i], pos);
        guibars_archetype->guibarsstate.models.data[i] = glms_rotate_z(guibars_archetype->guibarsstate.models.data[i], glm_rad(0.f));
        guibars_archetype->guibarsstate.models.data[i] = glms_rotate_y(guibars_archetype->guibarsstate.models.data[i], glm_rad(45.f));
        guibars_archetype->guibarsstate.models.data[i] = glms_rotate_x(guibars_archetype->guibarsstate.models.data[i], glm_rad(-45.f));
        guibars_archetype->guibarsstate.models.data[i] = glms_scale(guibars_archetype->guibarsstate.models.data[i], (vec3s){guiscalex, guiscaley, 1.f});
    }
    for (i32 i = 0; i < guibuttons_archetype->entity_data.entity_length; ++i) {
        // vec3s pos = dynamic_archetype->gamestate.positions.data[i];
        // vec3s pos = (vec3s){0.f};
        vec3s pos = dynamic_archetype->gamestate.positions.data[0];
        const f32 guiscalex = 0.5f;
        const f32 guiscaley = 0.5f;
        guibuttons_archetype->gui_buttons_state.models.data[i] = glms_mat4_identity();
        guibuttons_archetype->gui_buttons_state.models.data[i] = glms_translate(guibuttons_archetype->gui_buttons_state.models.data[i], pos);
        guibuttons_archetype->gui_buttons_state.models.data[i] = glms_rotate_z(guibuttons_archetype->gui_buttons_state.models.data[i], glm_rad(0.f));
        guibuttons_archetype->gui_buttons_state.models.data[i] = glms_rotate_y(guibuttons_archetype->gui_buttons_state.models.data[i], glm_rad(45.f));
        guibuttons_archetype->gui_buttons_state.models.data[i] = glms_rotate_x(guibuttons_archetype->gui_buttons_state.models.data[i], glm_rad(-45.f));
        guibuttons_archetype->gui_buttons_state.models.data[i] = glms_scale(guibuttons_archetype->gui_buttons_state.models.data[i], (vec3s){guiscalex, guiscaley, 1.f});
    }
    for (i32 i = 0; i < guibuttons_archetype->entity_data.entity_length; ++i) {
        f32 movement = -10.f;
        f32 increment = (f32)i * 3.f;
        guibuttons_archetype->gui_buttons_state.models.data[i] = glms_translate(guibuttons_archetype->gui_buttons_state.models.data[i], (vec3s){movement + increment, -8.f, 0.f});
    }
    // guibuttons_archetype->gui_buttons_state.models.data[ButtonTrait] = glms_translate(guibuttons_archetype->gui_buttons_state.models.data[ButtonTrait], (vec3s){-6.5f, -8.f, 0.f});
    // guibuttons_archetype->gui_buttons_state.models.data[ButtonAttack] = glms_translate(guibuttons_archetype->gui_buttons_state.models.data[ButtonAttack], (vec3s){-4.0f, -8.f, 0.f});
    // guibuttons_archetype->gui_buttons_state.models.data[ButtonPower] = glms_translate(guibuttons_archetype->gui_buttons_state.models.data[ButtonPower], (vec3s){-1.5f, -8.f, 0.f});
    // guibuttons_archetype->gui_buttons_state.models.data[ButtonSpecial] = glms_translate(guibuttons_archetype->gui_buttons_state.models.data[ButtonSpecial], (vec3s){1.5f, -8.f, 0.f});
    // guibuttons_archetype->gui_buttons_state.models.data[ButtonDefense] = glms_translate(guibuttons_archetype->gui_buttons_state.models.data[ButtonDefense], (vec3s){4.f, -8.f, 0.f});
    // guibuttons_archetype->gui_buttons_state.models.data[ButtonUltimate] = glms_translate(guibuttons_archetype->gui_buttons_state.models.data[ButtonUltimate], (vec3s){6.5f, -8.f, 0.f});
    // guibuttons_archetype->gui_buttons_state.models.data[ButtonDash] = glms_translate(guibuttons_archetype->gui_buttons_state.models.data[ButtonDash], (vec3s){-8.5f, -8.f, 0.f});
    // guibuttons_archetype->gui_buttons_state.models.data[ButtonInteract] = glms_translate(guibuttons_archetype->gui_buttons_state.models.data[ButtonInteract], (vec3s){-10.5f, -8.f, 0.f});
    for (i32 i = 0; i < sprite_archetype->entity_data.entity_length; ++i) {
        vec3s pos = dynamic_archetype->gamestate.positions.data[0];
        sprite_archetype->models.data[i] = glms_mat4_identity();
        sprite_archetype->models.data[i] = glms_translate(sprite_archetype->models.data[i], pos);
        sprite_archetype->models.data[i] = glms_rotate_z(sprite_archetype->models.data[i], glm_rad(0.f));
        sprite_archetype->models.data[i] = glms_rotate_y(sprite_archetype->models.data[i], glm_rad(0.f));
        sprite_archetype->models.data[i] = glms_rotate_x(sprite_archetype->models.data[i], glm_rad(-90.f));
        f32 const sprite_scale = 3.f;
        sprite_archetype->models.data[i] = glms_scale(sprite_archetype->models.data[i], (vec3s){sprite_scale, sprite_scale, sprite_scale});
    }
    for (i32 i = 0; i < slash_archetype->entity_data.entity_border; ++i) {
        vec3s pos = dynamic_archetype->gamestate.positions.data[i];
        vec3s rot = dynamic_archetype->gamestate.rotations.data[i];
        slash_archetype->models.data[i] = glms_mat4_identity();
        slash_archetype->models.data[i] = glms_translate(slash_archetype->models.data[i], pos);
        // note(ibrahim): rotations are stored in radians
        slash_archetype->models.data[i] = glms_rotate_z(slash_archetype->models.data[i], rot.z);
        slash_archetype->models.data[i] = glms_rotate_y(slash_archetype->models.data[i], rot.y);
        slash_archetype->models.data[i] = glms_rotate_x(slash_archetype->models.data[i], rot.x);
        // log(gamelog, "{%f, %f, %f}", rot.x, rot.y, rot.z);
        slash_archetype->models.data[i] = glms_scale(slash_archetype->models.data[i], (vec3s){1.f, 1.f, 1.f});
    }
#ifdef DEBUGRENDER
    for (i32 i = 0; i < 1; ++i) {
        tmodel = glms_mat4_identity();
        tmodel = glms_translate(tmodel, dynamic_archetype->gamestate.positions.data[EntityHero]);
        tmodel = glms_rotate_x(tmodel, dynamic_archetype->gamestate.rotations.data[EntityHero].x);
        tmodel = glms_rotate_y(tmodel, dynamic_archetype->gamestate.rotations.data[EntityHero].y);
        tmodel = glms_rotate_z(tmodel, dynamic_archetype->gamestate.rotations.data[EntityHero].z);
        tmodel = glms_scale(tmodel, (vec3s){1.f, 1.f, 1.f});
    }
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        dynamic_archetype->dbgstate.models.data[i] = glms_mat4_identity();
        dynamic_archetype->dbgstate.models.data[i] = glms_translate(dynamic_archetype->dbgstate.models.data[i], dynamic_archetype->gamestate.positions.data[i]);
        dynamic_archetype->dbgstate.models.data[i] = glms_rotate_x(dynamic_archetype->dbgstate.models.data[i], dynamic_archetype->gamestate.rotations.data[i].x);
        dynamic_archetype->dbgstate.models.data[i] = glms_rotate_y(dynamic_archetype->dbgstate.models.data[i], dynamic_archetype->gamestate.rotations.data[i].y);
        dynamic_archetype->dbgstate.models.data[i] = glms_rotate_z(dynamic_archetype->dbgstate.models.data[i], dynamic_archetype->gamestate.rotations.data[i].z);
        dynamic_archetype->dbgstate.models.data[i] = glms_scale(dynamic_archetype->dbgstate.models.data[i], dynamic_archetype->gamestate.scales.data[i]);
    }
#endif
    // for (i32 i = 0; i < 1; ++i) {
    //     dynamic_archetype->gfxskinstate.models.data[i] = glms_mat4_identity();
    //     dynamic_archetype->gfxskinstate.models.data[i] = glms_translate(dynamic_archetype->gfxskinstate.models.data[i], dynamic_archetype->gamestate.positions.data[i]);
    //     dynamic_archetype->gfxskinstate.models.data[i] = glms_rotate_x(dynamic_archetype->gfxskinstate.models.data[i], dynamic_archetype->gamestate.rotations.data[i].x);
    //     dynamic_archetype->gfxskinstate.models.data[i] = glms_rotate_y(dynamic_archetype->gfxskinstate.models.data[i], dynamic_archetype->gamestate.rotations.data[i].y);
    //     dynamic_archetype->gfxskinstate.models.data[i] = glms_rotate_z(dynamic_archetype->gfxskinstate.models.data[i], dynamic_archetype->gamestate.rotations.data[i].z);
    //     dynamic_archetype->gfxskinstate.models.data[i] = glms_scale(dynamic_archetype->gfxskinstate.models.data[i], dynamic_archetype->gamestate.scales.data[i]);
    //     dynamic_archetype->dbgstate.models.data[i] = dynamic_archetype->gfxskinstate.models.data[i];
    // }
    for (i32 i = 0; i < static_archetype->entity_data.entity_length; ++i) {
        static_archetype->gfxstate.models.data[i] = glms_mat4_identity();
        static_archetype->gfxstate.models.data[i] = glms_translate(static_archetype->gfxstate.models.data[i], static_archetype->gamestate.positions.data[i]);
        // static_archetype->gfxstate.models.data[i] = glms_rotate_x(static_archetype->gfxstate.models.data[i], static_archetype->gamestate.rotations.data[i].x);
        // static_archetype->gfxstate.models.data[i] = glms_rotate_y(static_archetype->gfxstate.models.data[i], static_archetype->gamestate.rotations.data[i].y);
        // static_archetype->gfxstate.models.data[i] = glms_rotate_z(static_archetype->gfxstate.models.data[i], static_archetype->gamestate.rotations.data[i].z);
        static_archetype->gfxstate.models.data[i] = glms_scale(static_archetype->gfxstate.models.data[i], static_archetype->gamestate.scales.data[i]);
        static_archetype->dbgstate.models.data[i] = static_archetype->gfxstate.models.data[i];
        // static_archetype->gfxstate.models.data[i] = static_archetype->gamestate.models.data[i];
    }
    for (i32 i = 0; i < ground_archetype->entity_data.entity_length; ++i) {
        ground_archetype->gfxstate.models.data[i] = glms_mat4_identity();
        ground_archetype->gfxstate.models.data[i] = glms_translate(ground_archetype->gfxstate.models.data[i], ground_archetype->gfxstate.positions.data[i]);
        // ground_archetype->gfxstate.models.data[i] = glms_rotate_x(ground_archetype->gfxstate.models.data[i], ground_archetype->gfxstate.rotations.data[i].x);
        // ground_archetype->gfxstate.models.data[i] = glms_rotate_y(ground_archetype->gfxstate.models.data[i], ground_archetype->gfxstate.rotations.data[i].y);
        // ground_archetype->gfxstate.models.data[i] = glms_rotate_z(ground_archetype->gfxstate.models.data[i], ground_archetype->gfxstate.rotations.data[i].z);
        // ground_archetype->gfxstate.models.data[i] = glms_scale(ground_archetype->gfxstate.models.data[i], ground_archetype->gfxstate.scales.data[i]);
        // ground_archetype->dbgstate.models.data[i] = ground_archetype->gfxstate.models.data[i];
        // ground_archetype->gfxstate.models.data[i] = ground_archetype->gfxstate.models.data[i];
    }
    for (i32 i = 0; i < light_archetype->entity_data.entity_length; ++i) {
        light_archetype->gfxstate.models.data[i] = glms_mat4_identity();
        // log("light archetype pos = %f, %f, %f", light_archetype->gfxstate.positions.data[i].x, light_archetype->gfxstate.positions.data[i].y, light_archetype->gfxstate.positions.data[i].z);
        light_archetype->gfxstate.models.data[i] = glms_translate(light_archetype->gfxstate.models.data[i], light_archetype->gfxstate.positions.data[i]);
        light_archetype->gfxstate.models.data[i] = glms_rotate_x(light_archetype->gfxstate.models.data[i], light_archetype->gfxstate.rotations.data[i].x);
        light_archetype->gfxstate.models.data[i] = glms_rotate_x(light_archetype->gfxstate.models.data[i], light_archetype->gfxstate.rotations.data[i].y);
        light_archetype->gfxstate.models.data[i] = glms_rotate_x(light_archetype->gfxstate.models.data[i], light_archetype->gfxstate.rotations.data[i].z);
        light_archetype->gfxstate.models.data[i] = glms_scale(light_archetype->gfxstate.models.data[i], light_archetype->gfxstate.scales.data[i]);
    }

    //--------------------------------------------------------------------------------------------------- 
    // $render
    //--------------------------------------------------------------------------------------------------- 
    glClearColor(backgroundcolor.x, backgroundcolor.y, backgroundcolor.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
#ifdef MRT
    glBindFramebuffer(GL_FRAMEBUFFER, game_framebuffer_payload->fbo);
#else
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
#endif
    glViewport(0, 0, gameviewport.width, gameviewport.height);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    GLenum bufs[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
    // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); // wireframe
    // glDrawBuffers(2, bufs);

    // ropsCheckError_();
    // light config
    glUseProgram(ShaderDataArray[resource_shader_light].id);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].ambient"), 0.05f, 0.05f, 0.05f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].diffuse"), 0.0f, 0.0f, 0.0f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].specular"), 0.6f, 0.6f, 0.6f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].diffuse"), 0.0f, 0.0f, 0.0f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].specular"), 0.6f, 0.6f, 0.6f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.0f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].specular"), 0.6f, 0.6f, 0.6f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.0f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].specular"), 0.6f, 0.6f, 0.6f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.direction"), light_sun.x, light_sun.y, light_sun.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.ambient"), light_sun_amb.x, light_sun_amb.y, light_sun_amb.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.diffuse"), light_sun_dif.x, light_sun_dif.y, light_sun_dif.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.specular"), light_sun_spc.x, light_sun_spc.y, light_sun_spc.z);

    glUseProgram(ShaderDataArray[resource_shader_skin].id);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].ambient"), 0.05f, 0.05f, 0.05f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].diffuse"), 0.0f, 0.0f, 0.0f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].specular"), 0.6f, 0.6f, 0.6f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].diffuse"), 0.0f, 0.0f, 0.0f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].specular"), 0.6f, 0.6f, 0.6f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.0f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].specular"), 0.6f, 0.6f, 0.6f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.0f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].specular"), 0.6f, 0.6f, 0.6f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.direction"), light_sun.x, light_sun.y, light_sun.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.ambient"), light_sun_amb.x, light_sun_amb.y, light_sun_amb.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.diffuse"), light_sun_dif.x, light_sun_dif.y, light_sun_dif.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.specular"), light_sun_spc.x, light_sun_spc.y, light_sun_spc.z);

    void *memory_position = NULL;
    Array_i32 frustum_cull_indices;

    memory_position = arenaGetPos(&memory->transient);
    frustum_cull_indices = Array_i32_reserve(&memory->transient, 1024);
    for (i32 i = 0; i < ground_archetype->entity_data.entity_length; ++i) {
        if(frustum_sphere_test(ground_archetype->gfxstate.positions.data[i], ground_archetype->gfxstate.bounding_radii.data[i], frustum_planes)) {
            Array_i32_append(&memory->transient, &frustum_cull_indices, i);
        }
    }
    // log(gamelog, "frustum_cull_indices.length = %llu", frustum_cull_indices.length);
    // for (i32 i = 0; i < ground_archetype->entity_data.entity_length; ++i) {
    for (i32 i = 0; i < frustum_cull_indices.length; ++i) {
        i32 index = frustum_cull_indices.data[i];
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, ground_archetype->gfxstate.textures.data[index]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_checkerfloor]);
        glUseProgram(ground_archetype->gfxstate.shaderPrograms.data[index].id);
        glUniform3f(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[index], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[index], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[index], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[index], "material.shininess"), 32.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[index], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[index], "model"), 1, GL_FALSE, &ground_archetype->gfxstate.models.data[index].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[index], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[index], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(ground_archetype->gfxstate.vaos.data[index]);
        glDrawElements(GL_TRIANGLES, ground_archetype->gfxstate.idxcounts.data[index], GL_UNSIGNED_INT, 0);
    }
    frustum_cull_indices.length = frustum_cull_indices.border = 0;
    arenaSetPos(&memory->transient, memory_position);

    //// glDisable(GL_DEPTH_TEST);
    //// for (i32 i = 0; i < sprite_archetype->entity_data.entity_length; ++i) {
    ////     if (sprite_archetype->is_active.data[i]) {
    ////         glActiveTexture(GL_TEXTURE0);
    ////         glBindTexture(GL_TEXTURE_2D, sprite_archetype->textures.data[i]);
    ////         glUseProgram(sprite_archetype->shaders.data[i].id);

    ////         glUniform4f(shaderUniformGet(&memory->permanent, &sprite_archetype->shaders.data[i], "Color"), 1.0f, 1.0f, 1.0f, 1.0f);
    ////         glUniform1i(shaderUniformGet(&memory->permanent, &sprite_archetype->shaders.data[i], "uFrameIndex"), sprite_archetype->frame_indices.data[i] % 60);
    ////         sprite_archetype->frame_indices.data[i] += 1;
    ////         glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &sprite_archetype->shaders.data[i], "model"), 1, GL_FALSE, &sprite_archetype->models.data[i].m00);
    ////         glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &sprite_archetype->shaders.data[i], "view"), 1, GL_FALSE, &view.m00);
    ////         glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &sprite_archetype->shaders.data[i], "proj"), 1, GL_FALSE, &proj.m00);

    ////         glBindVertexArray(sprite_archetype->vaos.data[i]);
    ////         glDrawElements(GL_TRIANGLES, sprite_archetype->idxcounts.data[i], GL_UNSIGNED_INT, 0);
    ////     }
    //// }
    //// glEnable(GL_DEPTH_TEST);

    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        Array_mat4s transforms = dynamic_archetype->actionstate.animators.data[i].finalbonematrices;
        // ---
        // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        // glLineWidth(5.f);
        // glDepthMask(GL_FALSE);
        // glDepthFunc(GL_LEQUAL);
        // glEnable(GL_CULL_FACE);
        // glCullFace(GL_FRONT);
        // glEnable(GL_POLYGON_OFFSET_LINE);
        // glPolygonOffset(-1.f, -1.f);
        // glActiveTexture(GL_TEXTURE0);
        // glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        // glUseProgram(ShaderDataArray[resource_shader_skinunlit].id);
        // glUniform4f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skinunlit], "Color"), 0.f, 0.f, 0.f, 1.f);
        // // glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skinunlit], "viewpos"), view.m03, view.m13, view.m23);
        // glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skinunlit], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
        // glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skinunlit], "view"), 1, GL_FALSE, &view.m00);
        // glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skinunlit], "proj"), 1, GL_FALSE, &proj.m00);
        // for (i32 k = 0; k < transforms.length; k++) {
        //     itos(k, boneindexstringbuffer);
        //     bcatcstr(finalbonesmatricesaccessor, "finalBonesMatrices[");
        //     bcatcstr(finalbonesmatricesaccessor, boneindexstringbuffer);
        //     bcatcstr(finalbonesmatricesaccessor, "]");
        //     glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skinunlit], bdata(finalbonesmatricesaccessor)), 1, GL_FALSE, &transforms.data[k].m00);
        //     bassign(finalbonesmatricesaccessor, emptystring);
        // }
        // glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skinunlit], "model"), 1, GL_FALSE, &dynamic_archetype->gfxskinstate.models.data[i].m00);
        // glBindVertexArray(dynamic_archetype->gfxskinstate.modelskins.data[i].meshes.data[0].vao);
        // glDrawElements(GL_TRIANGLES, dynamic_archetype->gfxskinstate.modelskins.data[i].meshes.data[0].indices.length, GL_UNSIGNED_INT, 0);
        // glDepthMask(GL_TRUE);
        // glDisable(GL_POLYGON_OFFSET_LINE);
        // glCullFace(GL_BACK);
        // glDisable(GL_CULL_FACE);
        // glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        // ---
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, dynamic_archetype->gfxskinstate.textures.data[i]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, dynamic_archetype->gfxskinstate.textures.data[i]);
        glUseProgram(ShaderDataArray[resource_shader_skin].id);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.shininess"), 32.0f);
        // glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "viewpos"), view.m03, view.m13, view.m23);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "viewpos"), cam_pos.x, cam_pos.y, cam_pos.z);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "proj"), 1, GL_FALSE, &proj.m00);
        static f32 star_shader_time_variable = 0.f;
        star_shader_time_variable += gameclocks.deltatime * .01f;
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "time"), star_shader_time_variable);
        for (i32 k = 0; k < transforms.length; k++) {
            itos(k, boneindexstringbuffer);
            bcatcstr(finalbonesmatricesaccessor, "finalBonesMatrices[");
            bcatcstr(finalbonesmatricesaccessor, boneindexstringbuffer);
            bcatcstr(finalbonesmatricesaccessor, "]");
            glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], bdata(finalbonesmatricesaccessor)), 1, GL_FALSE, &transforms.data[k].m00);
            bassign(finalbonesmatricesaccessor, emptystring);
        }
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "model"), 1, GL_FALSE, &dynamic_archetype->gfxskinstate.models.data[i].m00);
        glBindVertexArray(dynamic_archetype->gfxskinstate.modelskins.data[i].meshes.data[0].vao);
        glDrawElements(GL_TRIANGLES, dynamic_archetype->gfxskinstate.modelskins.data[i].meshes.data[0].indices.length, GL_UNSIGNED_INT, 0);
    }

    memory_position = arenaGetPos(&memory->transient);
    for (i32 i = 0; i < static_archetype->entity_data.entity_length; ++i) {
        if(frustum_sphere_test(static_archetype->gamestate.positions.data[i], static_archetype->gfxstate.bounding_radii.data[i], frustum_planes)) {
            Array_i32_append(&memory->transient, &frustum_cull_indices, i);
        }
    }
    // log(gamelog, "frustum_cull_indices.length = %llu", frustum_cull_indices.length);
    // for (i32 i = 0; i < static_archetype->entity_data.entity_length; ++i) {
    for (i32 i = 0; i < frustum_cull_indices.length; ++i) {
        i32 index = frustum_cull_indices.data[i];

        // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        // glLineWidth(5.f);
        // glEnable(GL_CULL_FACE);
        // glCullFace(GL_FRONT);
        // // glDepthFunc(GL_LESS);
        // glDepthFunc(GL_LEQUAL);
        // glDepthMask(GL_FALSE);
        // glEnable(GL_POLYGON_OFFSET_LINE);
        // glPolygonOffset(1.f, 1.f);

        // glActiveTexture(GL_TEXTURE0);
        // glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        // glUseProgram(ShaderDataArray[resource_shader_unlit].id);
        // glUniform4f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_unlit], "Color"), 0.f, 0.f, 0.0f, 1.f);
        // glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_unlit], "model"), 1, GL_FALSE, &static_archetype->gfxstate.models.data[index].m00);
        // glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_unlit], "view"), 1, GL_FALSE, &view.m00);
        // glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_unlit], "proj"), 1, GL_FALSE, &proj.m00);
        // glBindVertexArray(static_archetype->gfxstate.vaos.data[index]);
        // glDrawElements(GL_TRIANGLES, static_archetype->gfxstate.idxcounts.data[index], GL_UNSIGNED_INT, 0);

        // glDepthMask(GL_TRUE);
        // glCullFace(GL_BACK);
        // glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        // glDisable(GL_POLYGON_OFFSET_LINE);
        // glDisable(GL_CULL_FACE);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, static_archetype->gfxstate.textures.data[index]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_black]);
        glUseProgram(static_archetype->gfxstate.shaderPrograms.data[index].id);
        glUniform3f(shaderUniformGet(&memory->permanent, &static_archetype->gfxstate.shaderPrograms.data[index], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &static_archetype->gfxstate.shaderPrograms.data[index], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &static_archetype->gfxstate.shaderPrograms.data[index], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &static_archetype->gfxstate.shaderPrograms.data[index], "material.shininess"), 32.0f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->gfxstate.shaderPrograms.data[index], "model"), 1, GL_FALSE, &static_archetype->gfxstate.models.data[index].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->gfxstate.shaderPrograms.data[index], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->gfxstate.shaderPrograms.data[index], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(static_archetype->gfxstate.vaos.data[index]);
        glDrawElements(GL_TRIANGLES, static_archetype->gfxstate.idxcounts.data[index], GL_UNSIGNED_INT, 0);
    }
    frustum_cull_indices.length = frustum_cull_indices.border = 0;
    arenaSetPos(&memory->transient, memory_position);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    for (i32 i = 0; i < slash_archetype->entity_data.entity_border; ++i) {
        // if (slash_archetype->is_active.data[i]) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, slash_archetype->textures.data[i]);
            glUseProgram(slash_archetype->shaders.data[i].id);

            // log(gamelog, "ranges{%f, %f}", slash_archetype->frame_ranges.data[i].x, slash_archetype->frame_ranges.data[i].y);
            if (i == 0) {
                glUniform4f(shaderUniformGet(&memory->permanent, &slash_archetype->shaders.data[i], "uColor"), 1.0f, 0.5f, 1.0f, 1.0f);
            } else {
                glUniform4f(shaderUniformGet(&memory->permanent, &slash_archetype->shaders.data[i], "uColor"), 1.0f, 1.0f, 0.5f, 1.0f);
            }
            glUniform1f(shaderUniformGet(&memory->permanent, &slash_archetype->shaders.data[i], "uStartTime"), slash_archetype->frame_ranges.data[i].x * gameclocks.fixedtimestep);
            glUniform1f(shaderUniformGet(&memory->permanent, &slash_archetype->shaders.data[i], "uEndTime"), slash_archetype->frame_ranges.data[i].y * gameclocks.fixedtimestep);
            glUniform1f(shaderUniformGet(&memory->permanent, &slash_archetype->shaders.data[i], "uTime"), slash_archetype->frame_elapsed_times.data[i]);

            // log(gamelog, "time elapsed: %f", (f32)gameclocks.timeelapsed);
            slash_archetype->frame_elapsed_times.data[i] += gameclocks.fixedtimestep;
            // slash_archetype->frame_indices.data[i] += 1;
            glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &slash_archetype->shaders.data[i], "model"), 1, GL_FALSE, &slash_archetype->models.data[i].m00);
            glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &slash_archetype->shaders.data[i], "view"), 1, GL_FALSE, &view.m00);
            glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &slash_archetype->shaders.data[i], "proj"), 1, GL_FALSE, &proj.m00);

            glBindVertexArray(slash_archetype->vaos.data[i]);
            glDrawElements(GL_TRIANGLES, slash_archetype->idxcounts.data[i], GL_UNSIGNED_INT, 0);
        // }
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // for (i32 i = 0; i < light_archetype->entity_data.entity_length; ++i) {
    //     glActiveTexture(GL_TEXTURE0);
    //     glBindTexture(GL_TEXTURE_2D, light_archetype->gfxstate.textures.data[i]);
    //     glUseProgram(light_archetype->gfxstate.shaderPrograms.data[i].id);
    //     glUniform4f(shaderUniformGet(&memory->permanent, &light_archetype->gfxstate.shaderPrograms.data[i], "Color"), 1.0f, 1.0f, 1.0f, 1.0f);
    //     glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &light_archetype->gfxstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &light_archetype->gfxstate.models.data[i].m00);
    //     glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &light_archetype->gfxstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
    //     glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &light_archetype->gfxstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
    //     glBindVertexArray(light_archetype->gfxstate.vaos.data[i]);
    //     glDrawElements(GL_TRIANGLES, light_archetype->gfxstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    // }

#ifdef DEBUGRENDER
    glDisable(GL_DEPTH_TEST);
    for (i32 i = 0; i < dynamic_archetype->entity_data.entity_length; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, dynamic_archetype->dbgstate.textures.data[i]);
        glUseProgram(dynamic_archetype->dbgstate.shaderPrograms.data[i].id);
        glUniform4f(shaderUniformGet(&memory->permanent, &dynamic_archetype->dbgstate.shaderPrograms.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        // glUniform4f(shaderUniformGet(&memory->permanent, &dynamic_archetype->dbgstate.shaderPrograms.data[i], "ColorNonExistent"), 0.0f, 1.0f, 0.0f, 1.0f);
        // ropsCheckError_();
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &dynamic_archetype->dbgstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &dynamic_archetype->dbgstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &dynamic_archetype->dbgstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &dynamic_archetype->dbgstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(dynamic_archetype->dbgstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, dynamic_archetype->dbgstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < static_archetype->entity_data.entity_length; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, static_archetype->dbgstate.textures.data[i]);
        glUseProgram(static_archetype->dbgstate.shaderPrograms.data[i].id);
        glUniform4f(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &static_archetype->dbgstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(static_archetype->dbgstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, static_archetype->dbgstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < 3; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, static_archetype->dbgstate.textures.data[i]);
        glUseProgram(static_archetype->dbgstate.shaderPrograms.data[i].id);
        glUniform4f(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "Color"), 1.0f, 0.0f, 1.0f, 1.0f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &tptsmodl[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(MeshDataArray[resource_mesh_box].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_box].indices_count, GL_UNSIGNED_INT, 0);
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);  
    for (i32 i = 0; i < 1; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        glUseProgram(ShaderDataArray[resource_shader_unlit].id);
        glUniform4f(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "Color"), 1.0f, 0.0f, 1.0f, 0.3f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &tmodel.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &static_archetype->dbgstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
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
    for (i32 i = 0; i < guibars_archetype->entity_data.entity_length; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        glUseProgram(ShaderDataArray[resource_shader_gui].id);

        glUniform4f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "Color"), 1.0f, 0.0f, 0.0f, 1.0f);
        f32 hpscale = dynamic_archetype->attribstate.health.data[i] / dynamic_archetype->attribstate.maxhealth.data[i];
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "normalized_health"), hpscale);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "model"), 1, GL_FALSE, &guibars_archetype->guibarsstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "proj"), 1, GL_FALSE, &proj.m00);

        glBindVertexArray(MeshDataArray[resource_mesh_sprite].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_sprite].indices_count, GL_UNSIGNED_INT, 0);
    }
    guibuttonCopyDataToGPUBuffer(dynamic_archetype, gpubuffer_buttons_state, ButtonCount);
    for (i32 i = 0; i < ButtonCount; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, guibuttons_archetype->gui_buttons_state.textures.data[i]);
        glUseProgram(ShaderDataArray[resource_shader_action].id);

        glUniform4f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "Color"), 1.0f, 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "normalized_value"), gpubuffer_buttons_state[i] / gpubuffer_buttons_max_state[i]);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "model"), 1, GL_FALSE, &guibuttons_archetype->gui_buttons_state.models.data[i].m00);
        // glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "model"), 1, GL_FALSE, &dynamic_archetype->gfxskinstate.models.data[EntityHero].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "proj"), 1, GL_FALSE, &proj.m00);

        glBindVertexArray(MeshDataArray[resource_mesh_sprite].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_sprite].indices_count, GL_UNSIGNED_INT, 0);
    }
    glEnable(GL_DEPTH_TEST);

    return;
}
