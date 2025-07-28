#include "njin.h"
#include "bstrlib.h"
#include "cglm/struct/cam.h"
// #include "win32_njin.h"
#include <stdio.h>
#include "strops.h"

static_global f32 last_angle;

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
    resource_mesh_triangle,
    resource_mesh_count
};
MeshData MeshDataArray[resource_mesh_count];

enum ResourceMeshSkinId {
    resource_meshskin_g,
    resource_meshskin_d,
    resource_meshskin_count,
};
ModelSkin ModelSkinDataArray[resource_meshskin_count];

enum ResourceAnimId {
    resource_anim_idle,
    resource_anim_run,
    resource_anim_main,
    resource_anim_swipeslow,
    resource_anim_powerslow,
    resource_anim_shout,
    resource_anim_magic,
    resource_anim_trait,
    resource_anim_power,
    resource_anim_dash,
    resource_anim_count,
};
Animation AnimationDataArray[resource_anim_count];

#include "models/circle.h"
#include "models/box.h"
#include "models/wall.h"
#include "models/pig.h"
#include "models/crag.h"
#include "models/column.h"
#include "models/ground.h"
#include "models/square.h"
#include "models/angel.h"
#include "models/sprite.h"

bool f32_ep_eq(f32 x, f32 y) { return fabs(x - y) < epsilon; }
//---------------------------------------------------------------------------------------------------
// physics
//---------------------------------------------------------------------------------------------------
typedef enum Shape Shape;
enum Shape {
    shape_circle,
    shape_box,
    shape_count
};

typedef struct Triangle3 Triangle3;
struct Triangle3 {
    vec3s p0;
    vec3s p1;
    vec3s p2;
};

typedef struct Triangle4 Triangle4;
struct Triangle4 {
    vec4s p0;
    vec4s p1;
    vec4s p2;
};

//---------------------------------------------------------------------------------------------------
// entity
//---------------------------------------------------------------------------------------------------
i32 EntityHero = 0;
i32 EntityLight0;
i32 EntityLight1;
i32 EntityLight2;
i32 EntityLight3;

//---------------------------------------------------------------------------------------------------
// global 
//---------------------------------------------------------------------------------------------------
// GameState *gamestate = NULL;
// GfxState *gfxstate = NULL;
static_global i32 dynamic_entities_to_alloc = 64;
static_global StaticArchetype *staticarchetype = NULL;
static_global DynamicArchetype *dynamicarchetype = NULL;
static_global GroundArchetype *ground_archetype = NULL;
static_global LightArchetype *lightarchetype = NULL;
static_global GuiBarsArchetype *guibarsarchetype = NULL;
static_global GuiButtonsArchetype *guibuttonsarchetype = NULL;
static_global f32 cooldown_actionmain = 0.f;
static_global f32 cooldown_actionspecial = 0.f;

// MVP perspective matrices
mat4s view;
mat4s proj;
mat4s model;

// MVP orthographic matrices
mat4s guiview;
mat4s guiproj;
mat4s guimodel;

// lightdata
u32 light_vao;
vec3s light_dir;
vec3s light_dir_amb;
vec3s light_dir_dif;
vec3s light_dir_spc;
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

void collideCircles(GameState *gamestate, i32 entity_a, i32 entity_b) {
    // collisions
    f32 r0 = gamestate->scales.data[entity_a].x;
    vec3s p0 = gamestate->positions.data[entity_a];

    f32 r1 = gamestate->scales.data[entity_b].x;
    vec3s p1 = gamestate->positions.data[entity_b];

    vec3s p0p1 = glms_vec3_sub(p0, p1);
    f32 dist = glms_vec3_norm(p0p1);
    f32 r0r1 = r0 + r1;

    static_local bool coll = false;
    if (dist < r0r1 && dist != 0.f) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // gamestate->positions.data[entity_a] = glms_vec3_add(gamestate->positions.data[entity_a], impulse_vec);
        gamestate->velocities.data[entity_a] = glms_vec3_add(gamestate->velocities.data[entity_a], impulse_vec);

        impulse_vec = glms_vec3_scale(impulse_vec, -1.f);
        gamestate->velocities.data[entity_b] = glms_vec3_add(gamestate->velocities.data[entity_b], impulse_vec);
        printf("%d, %f\n", coll, dist);
    } else {
        coll = false;
        printf("%d, %f\n", coll, dist);
    }
}

void collide_circles_single(GameState *gamestate, i32 entity_a, i32 entity_b) {
    // collisions
    f32 r0 = gamestate->scales.data[entity_a].x;
    vec3s p0 = gamestate->positions.data[entity_a];

    f32 r1 = gamestate->scales.data[entity_b].x;
    vec3s p1 = gamestate->positions.data[entity_b];

    vec3s p0p1 = glms_vec3_sub(p0, p1);
    f32 dist = glms_vec3_norm(p0p1);
    f32 r0r1 = r0 + r1;

    static_local bool coll = false;
    if (dist < r0r1 && dist != 0.f && entity_a != entity_b) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // update pos vs vel
        // gamestate->velocities.data[entity_a] = glms_vec3_add(gamestate->velocities.data[entity_a], impulse_vec);
        gamestate->positions.data[entity_a] = glms_vec3_add(gamestate->positions.data[entity_a], impulse_vec);

        // push vector
        impulse_vec = glms_vec3_scale(impulse_vec, -1.f);
        impulse_vec = glms_vec3_scale(impulse_vec, gamestate->speeds.data[entity_b]);
        gamestate->positions.data[entity_b] = glms_vec3_add(gamestate->positions.data[entity_b], impulse_vec);
        // printf("%d, %f\n", coll, dist);
    } else {
        coll = false;
        // printf("%d, %f\n", coll, dist);
    }
}

void collideBoxesSystem(GameState *gamestate, i32 entity_a, i32 entity_b) {
    // AABB
}

// a = circle, b = box
void collide_circles_boxes_single(GameState *gamestate, i32 entity_a, i32 entity_b) {
    // printf("CB\n");
    f32 cx = gamestate->positions.data[entity_a].x;
    f32 cy = gamestate->positions.data[entity_a].y;
    f32 testx = cx;
    f32 testy = cy;
    f32 rx = gamestate->positions.data[entity_b].x - gamestate->scales.data[entity_b].x;
    f32 ry = gamestate->positions.data[entity_b].y - gamestate->scales.data[entity_b].y;
    f32 rw = gamestate->scales.data[entity_b].x * 2.f;
    f32 rh = gamestate->scales.data[entity_b].y * 2.f;
    if (cx < rx) {
        testx = rx;
    } else if (cx > rx + rw) {
        testx = rx + rw;
    }
    if (cy < ry) {
        testy = ry;
    } else if (cy > ry + rh) {
        testy = ry + rh;
    }
    f32 distx = cx - testx;
    f32 disty = cy - testy;
    f32 dist = (f32)sqrt((distx * distx) + (disty * disty));
    // printf("dist = %f\n", dist);
    f32 r0r1 = gamestate->scales.data[entity_a].x * .5f + gamestate->scales.data[entity_b].x * .5f;
    // printf("r0r1 = %f\n", r0r1);
    static_local bool bccoll = false;
    if (dist <= gamestate->scales.data[entity_a].x) {
        bccoll = true;
        // f32 impulse = r0r1 - dist + gamestate->speeds.data[entity_a] * .5f;
        f32 impulse = r0r1 - dist;
        vec3s p0p1 = glms_vec3_sub(gamestate->positions.data[entity_a], gamestate->positions.data[entity_b]);
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        // vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // printf("np0p1 = {%f, %f, %f}\n", np0p1.x, np0p1.y, np0p1.z);
        vec3s ortho = {0.f};
        const f32 threshold = .85f;
        if (np0p1.x > threshold) {
            ortho.x = 1.f;
        } else if (np0p1.x < -threshold) {
            ortho.x = -1.f;
        } else if (np0p1.y > threshold) {
            ortho.y = 1.f;
        } else if (np0p1.y < -threshold) {
            ortho.y = -1.f;
        } else {
            ortho.x = np0p1.x;
            ortho.y = np0p1.y;
            ortho.z = np0p1.z;
        }
        // printf("ortho = {%f, %f, %f}\n", ortho.x, ortho.y, ortho.z);
        vec3s impulse_vec = glms_vec3_scale(ortho, impulse);
        // update pos vs vel
        // gamestate->velocities.data[entity_a] = glms_vec3_add(gamestate->velocities.data[entity_a], impulse_vec);
        gamestate->positions.data[entity_a] = glms_vec3_add(gamestate->positions.data[entity_a], impulse_vec);
        // printf("bccoll = %d\n", bccoll);
    } else {
        bccoll = false;
        // printf("bccoll = %d\n", bccoll);
    }
}

void collideCirclesSystem(GameState *gamestate_a, i32 entity_a, GameState *gamestate_b, i32 entity_b) {
    // collisions
    // component0
    f32 r0 = gamestate_a->scales.data[entity_a].x;
    vec3s p0 = gamestate_a->positions.data[entity_a];

    // component1
    f32 r1 = gamestate_b->scales.data[entity_b].x;
    vec3s p1 = gamestate_b->positions.data[entity_b];

    vec3s p0p1 = glms_vec3_sub(p0, p1);
    f32 dist = glms_vec3_norm(p0p1);
    f32 r0r1 = r0 + r1;

    static_local bool coll = false;
    // if (dist < r0r1 && dist != 0.f && entity_a != entity_b) {
    if (dist < r0r1 && dist != 0.f) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        // f32 speed = glms_vec3_norm(gamestate_b->velocities.data[entity_b]);
        // vec3s impulse_vec = glms_vec3_scale(np0p1, impulse * speed);
        vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // update pos vs vel
        // gamestate->velocities.data[entity_a] = glms_vec3_add(gamestate->velocities.data[entity_a], impulse_vec);
        gamestate_a->positions.data[entity_a] = glms_vec3_add(gamestate_a->positions.data[entity_a], impulse_vec);
        // note(ibrahim): one way of stopping the pushing is to mult by speed which should be set to zero during execution of action
        // gamestate_a->positions.data[entity_a] = glms_vec3_add(gamestate_a->positions.data[entity_a], glms_vec3_scale(impulse_vec, gamestate_a->speeds.data[entity_a]));

        // push vector
        // impulse_vec = glms_vec3_scale(impulse_vec, -1.f);
        // impulse_vec = glms_vec3_scale(impulse_vec, gamestate_b->speeds.data[entity_b]);
        // gamestate_b->positions.data[entity_b] = glms_vec3_add(gamestate_b->positions.data[entity_b], impulse_vec);
        // printf("%d, %f\n", coll, dist);
    } else {
        coll = false;
        // printf("%d, %f\n", coll, dist);
    }
}

void collideCircleBoxesSystem(GameState *gamestate_a, i32 entity_a, GameState *gamestate_b, i32 entity_b) {
    f32 cx = gamestate_a->positions.data[entity_a].x;
    f32 cy = gamestate_a->positions.data[entity_a].z;
    f32 testx = cx;
    f32 testy = cy;
    f32 rx = gamestate_b->positions.data[entity_b].x - gamestate_b->scales.data[entity_b].x;
    f32 ry = gamestate_b->positions.data[entity_b].z - gamestate_b->scales.data[entity_b].z;
    f32 rw = gamestate_b->scales.data[entity_b].x * 2.f;
    f32 rh = gamestate_b->scales.data[entity_b].z * 2.f;
    if (cx < rx) {
        testx = rx;
    } else if (cx > rx + rw) {
        testx = rx + rw;
    }
    if (cy < ry) {
        testy = ry;
    } else if (cy > ry + rh) {
        testy = ry + rh;
    }
    f32 distx = cx - testx;
    f32 disty = cy - testy;
    f32 dist = (f32)sqrt((distx * distx) + (disty * disty));
    // printf("dist = %f\n", dist);
    f32 r0r1 = gamestate_a->scales.data[entity_a].x * .5f + gamestate_b->scales.data[entity_b].x * .5f;
    // printf("r0r1 = %f\n", r0r1);
    static_local bool bccoll = false;
    if (dist <= gamestate_a->scales.data[entity_a].x) {
        bccoll = true;
        // f32 impulse = r0r1 - dist + gamestate->speeds.data[entity_a] * .5f;
        // fixed bug, investigate why
        // f32 impulse = r0r1 - dist;
        f32 impulse = gamestate_a->scales.data[entity_a].x - dist;
        vec3s p0p1 = glms_vec3_sub(gamestate_a->positions.data[entity_a], gamestate_b->positions.data[entity_b]);
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        // vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // printf("np0p1 = {%f, %f, %f}\n", np0p1.x, np0p1.y, np0p1.z);
        vec3s ortho = (vec3s){0.f};
        const f32 threshold = .85f;
        if (fabsf(np0p1.x) > threshold) {
            // ortho = glms_vec3_ortho(np0p1);
            ortho.x = (np0p1.x > 0.f) ? 1.f : -1.f;
        } else if (fabsf(np0p1.y) > threshold) {
            // ortho = glms_vec3_ortho(np0p1);
            ortho.y = (np0p1.y > 0.f) ? 1.f : -1.f;
        } else {
            ortho.x = np0p1.x;
            ortho.y = np0p1.y;
            ortho.z = np0p1.z;
            // glms_vec3_ortho();
        }
        // if (np0p1.x > threshold) {
        //     ortho.x = 1.f;
        // } else if (np0p1.x < -threshold) {
        //     ortho.x = -1.f;
        // } else if (np0p1.z > threshold) {
        //     ortho.z = 1.f;
        // } else if (np0p1.z < -threshold) {
        //     ortho.z = -1.f;
        // } else {
        //     ortho.x = np0p1.x;
        //     ortho.y = np0p1.y;
        //     ortho.z = np0p1.z;
        // }
        // printf("ortho = {%f, %f, %f}\n", ortho.x, ortho.y, ortho.z);
        ortho = glms_vec3_normalize(ortho);
        vec3s impulse_vec = glms_vec3_scale(ortho, impulse);
        // update pos vs vel
        // gamestate->velocities.data[entity_a] = glms_vec3_add(gamestate->velocities.data[entity_a], impulse_vec);
        gamestate_a->positions.data[entity_a] = glms_vec3_add(gamestate_a->positions.data[entity_a], impulse_vec);
        // printf("bccoll = %d\n", bccoll);
    } else {
        bccoll = false;
        // printf("bccoll = %d\n", bccoll);
    }
}

void collide(GameState *gamestate_a, i32 entity_a, GameState *gamestate_b, i32 entity_b) {
    u32 shape_a = gamestate_a->shapes.data[entity_a];
    u32 shape_b = gamestate_b->shapes.data[entity_b];
    if (shape_a == shape_circle && shape_b == shape_circle) {
        collideCirclesSystem(gamestate_a, entity_a, gamestate_b, entity_b);
    // } else if (shape_a == shape_box && shape_b == shape_box) {
        // collideBoxesSystem(gamestate, entity_a, entity_b);
    } else if (shape_a == shape_circle && shape_b == shape_box) {
        collideCircleBoxesSystem(gamestate_a, entity_a, gamestate_b, entity_b);
    } else if (shape_a == shape_box && shape_b == shape_circle) {
        // collideCircleBoxesSystem(gamestate_b, entity_b, gamestate_a, entity_a);
    }
}

//---------------------------------------------------------------------------------------------------
// gameplay
//---------------------------------------------------------------------------------------------------

void gameStateSetAngleToVelocity(GameState *gamestate, i32 entity) {
    // vec3s vel = (vec3s){input->Controllers[0].StickAverage.x, 0.f, 0.f};
    // vec3s b = (vec3s){0.f, input->Controllers[0].StickAverage.y, 0.f};
    // vec3s vel = (vec3s){ input->Controllers[1].StickAverage.x, input->Controllers[1].StickAverage.y, 0.f };
    vec3s vel = (vec3s){ gamestate->velocities.data[entity].x, 0.f, gamestate->velocities.data[entity].z};
    vel = glms_vec3_normalize(vel);
    // printf("vel = {%f, %f, %f}\n", vel.x, vel.y, vel.z);
    // vec2s vel = input->Controllers[1].StickAverage;
    // printf("%f, %f\n", vel.x, vel.y);
    vec3s b = (vec3s){ 0.f, 0.f, 1.f }; // reference vector to extract angle
    if (glms_vec3_norm(vel)) {
        gamestate->rotations.data[entity].y = glms_vec3_angle(vel, b);
        if (vel.x < 0.f) {
            b = glms_vec3_scale(b, -1.f);
            gamestate->rotations.data[entity].y = glms_vec3_angle(vel, b);
            gamestate->rotations.data[entity].y += Pi;
        }
    }
    // printf("rot.z = %f\n", glm_deg(gamestate->rotations.data[entity].z));
    // printf("norm = %f\n", glms_vec3_norm(vel));
    // printf("dot = %f\n", glms_vec3_dot(vel, b));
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
void gridUpdateEntities(Arena *arena, DynamicArchetype *dynamicarchetype, f32 cellsize) {
    grid = Map_Array_i32_create(arena);
    for (i32 i = 0; i < dynamicarchetype->entitydata.entitycount; i++) {
        vec3s pos = dynamicarchetype->gamestate.positions.data[i];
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

// is a facing b?
bool isFacing(GameState *gamestate, i32 entity_a, i32 entity_b, f32 range) {
    vec3s heropos = gamestate->positions.data[entity_a];
    // log("hero {%f, %f, %f}", heropos.x, heropos.y, heropos.z);
    vec3s enemypos = gamestate->positions.data[entity_b];
    // log("enemy {%f, %f, %f}", enemypos.x, enemypos.y, enemypos.z);
    vec3s hero2enemy = glms_vec3_sub(enemypos, heropos);
    f32 dist = glms_vec3_norm(hero2enemy);
    // printf("distance hero enemy = %f\n", dist);
    vec3s herofacing = (vec3s){0.f, 0.f, 1.f};
    herofacing = glms_vec3_rotate(herofacing, gamestate->rotations.data[entity_a].y, (vec3s){0.f, 1.f, 0.f});
    // log("herofacing = {%f, %f, %f}", herofacing.x, herofacing.y, herofacing.z);
    f32 dot = glms_dot(glms_vec3_normalize(herofacing), glms_vec3_normalize(hero2enemy));
    // BUG: conditional logging makes this problematic yikes!
    // log("dot = %f", dot);
    return dist < range && dot > .75f ? true : false;
    // printf("can_attack = %d\n", can_attack);
    // printf("enemy health = %f\n", gamestate->health.data[entity_b]);
}

bool isInsideRadius(GameState *gamestate, i32 entity_a, i32 entity_b, f32 radius) {
    vec3s heropos = gamestate->positions.data[entity_a];
    // log("hero {%f, %f, %f}", heropos.x, heropos.y, heropos.z);
    vec3s enemypos = gamestate->positions.data[entity_b];
    // log("enemy {%f, %f, %f}", enemypos.x, enemypos.y, enemypos.z);
    vec3s hero2enemy = glms_vec3_sub(enemypos, heropos);
    f32 dist = glms_vec3_norm(hero2enemy);
    // printf("distance hero enemy = %f\n", dist);
    // log("herofacing = {%f, %f, %f}", herofacing.x, herofacing.y, herofacing.z);
    return dist < radius ? true : false;
    // printf("can_attack = %d\n", can_attack);
    // printf("enemy health = %f\n", gamestate->health.data[entity_b]);
}

Triangle3 buildVisibilityTriangle3(f32 depth, f32 width, f32 height) {
    return (Triangle3) {
        .p1.x = width,
        .p1.y = height,
        .p1.z = depth,
        .p2.x = -width,
        .p2.y = height,
        .p2.z = depth,
    };
}

Triangle4 buildVisibilityTriangle4(f32 depth, f32 width, f32 height) {
    return (Triangle4) {
        .p0.w = 1.f,
        .p1.x = width,
        .p1.y = height,
        .p1.z = depth,
        .p1.w = 1.f,
        .p2.x = -width,
        .p2.y = height,
        .p2.z = depth,
        .p2.w = 1.f,
    };
}

Triangle4 buildVisibilityTriangle4FromTriangle3(Triangle3 triangle) {
    return (Triangle4) {
        .p0.x = triangle.p0.x,
        .p0.y = triangle.p0.y,
        .p0.z = triangle.p0.z,
        .p0.w = 1.f,
        .p1.x = triangle.p1.x,
        .p1.y = triangle.p1.y,
        .p1.z = triangle.p1.z,
        .p1.w = 1.f,
        .p2.x = triangle.p2.x,
        .p2.y = triangle.p2.y,
        .p2.z = triangle.p2.z,
        .p2.w = 1.f,
    };
}

// is a facing b?
bool isInsideTriangle(GameState *gamestate, i32 entity_a, i32 entity_b, Triangle4 triangle) {
    vec3s enemypos = gamestate->positions.data[entity_b];
    vec4s tp0 = triangle.p0;
    vec4s tp1 = triangle.p1;
    vec4s tp2 = triangle.p2;

    f32 areaOrig = fabs((tp1.x-tp0.x) * (tp2.z-tp0.z) - (tp2.x-tp0.x) * (tp1.z-tp0.z));
    f32 area0 = fabs((tp0.x-enemypos.x) * (tp1.z-enemypos.z) - (tp1.x-enemypos.x) * (tp0.z-enemypos.z));
    f32 area1 = fabs((tp1.x-enemypos.x) * (tp2.z-enemypos.z) - (tp2.x-enemypos.x) * (tp1.z-enemypos.z));
    f32 area2 = fabs((tp2.x-enemypos.x) * (tp0.z-enemypos.z) - (tp0.x-enemypos.x) * (tp2.z-enemypos.z));
    f32 areasum = area0 + area1 + area2;
    /*log("[%d]:", entity_b);*/
    /*log("sum = %f", areasum);*/
    /*log("org = %f", areaOrig);*/
    /*log("coll = %d", f32_ep_eq(areasum, areaOrig));*/
    if (f32_ep_eq(areasum, areaOrig)) {
        // log("colliding           ");
        return true;
    } else {
        // log("not colliding       ");
        return false;
    }
}

void damageApply(AttribState *attribstate, i32 instigatorid, i32 receiverid) {
    attribstate->health.data[receiverid] -= attribstate->damage.data[instigatorid];
    attribstate->health.data[receiverid] = glm_clamp(attribstate->health.data[receiverid], 0.f, attribstate->maxhealth.data[receiverid]);
}

void damageApplyPierce(Arena *arena, DynamicArchetype *dynamicarchetype) {
    // printf("execute: damageApplyPierce\n");
    for (int i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        for (int j = 0; j < dynamicarchetype->entitydata.entitycount; ++j) {
            if (i != j) {
                // log("{%d, %d}, isfacing: %d", i, j, isFacing(&dynamicarchetype->gamestate, i, j, 3.f));
                //  && dynamicarchetype->actionstate.animationtime.data[i] < dynamicarchetype->actionstate.actionreset.data[i] + 0.1f
                // if (dynamicarchetype->actionstate.actionactuated.data[i] == false) { }
                // printf("isfacing: %d\n", isFacing(&dynamicarchetype->gamestate, i, j, 3.f));
                // printf("actiontime >= actionreset: %d\n", dynamicarchetype->actionstate.actiontime.data[i] >= dynamicarchetype->actionstate.actionreset.data[i]);
                // printf("actionactuated: %d\n", dynamicarchetype->actionstate.actionactuated.data[i] == false);
                if (isFacing(&dynamicarchetype->gamestate, i, j, 3.f) && 
                    dynamicarchetype->actionstate.actiontime.data[i] >= dynamicarchetype->actionstate.actionreset.data[i] && 
                    dynamicarchetype->actionstate.actionactuated.data[i] == false) {
                        dynamicarchetype->actionstate.actionactuated.data[i] = true;
                        // do damage
                        damageApply(&dynamicarchetype->attribstate, i, j);
                        // dynamicarchetype->attribstate.health.data[j] -= dynamicarchetype->attribstate.damage.data[i];
                        // dynamicarchetype->attribstate.health.data[j] = glm_clamp(dynamicarchetype->attribstate.health.data[j], 0.f, dynamicarchetype->attribstate.maxhealth.data[j]);
                }
            }
        }
    }
}

void damageApplyCleaved(Arena *arena, DynamicArchetype *dynamicarchetype, i32 entityid) {
    // printf("execute: damageApplyCleaved\n");
    // log("entityheropos = {%f, %f, %f}", dynamicarchetype->gamestate.positions.data[entityid].x, dynamicarchetype->gamestate.positions.data[entityid].y, dynamicarchetype->gamestate.positions.data[entityid].z); 
    // log("tpos0 = {%f, %f, %f}", visibilitytriangle4.p0.x, visibilitytriangle4.p0.y, visibilitytriangle4.p0.z);
    // log("tpos1 = {%f, %f, %f}", visibilitytriangle4.p1.x, visibilitytriangle4.p1.y, visibilitytriangle4.p1.z);
    // log("tpos2 = {%f, %f, %f}", visibilitytriangle4.p2.x, visibilitytriangle4.p2.y, visibilitytriangle4.p2.z);
    // NOTE: Arena sub_arena = arenaFrame(&current_arena)
    void *pos = arenaGetPos(arena);
    visibilitytriangle4 = buildVisibilityTriangle4FromTriangle3(visibilitytriangle3); // object space
    tmodel = glms_mat4_identity();
    tmodel = glms_translate(tmodel, dynamicarchetype->gamestate.positions.data[entityid]);
    tmodel = glms_rotate_x(tmodel, dynamicarchetype->gamestate.rotations.data[entityid].x);
    tmodel = glms_rotate_y(tmodel, dynamicarchetype->gamestate.rotations.data[entityid].y);
    tmodel = glms_rotate_z(tmodel, dynamicarchetype->gamestate.rotations.data[entityid].z);
    tmodel = glms_scale(tmodel, (vec3s){1.f, 1.f, 1.f});
    visibilitytriangle4.p0 = glms_mat4_mulv(tmodel, visibilitytriangle4.p0);
    visibilitytriangle4.p1 = glms_mat4_mulv(tmodel, visibilitytriangle4.p1);
    visibilitytriangle4.p2 = glms_mat4_mulv(tmodel, visibilitytriangle4.p2);
    Array_i32 entitiestodamage = {0};
    for (int i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        if (i != entityid) {
            if (isInsideTriangle(&dynamicarchetype->gamestate, entityid, i, visibilitytriangle4)) {
                Array_i32_append(arena, &entitiestodamage, i);
            }
        }
    }
    // log("entitiestodamage.length = %llu", entitiestodamage.length);
    if ((dynamicarchetype->actionstate.actiontime.data[entityid] >= dynamicarchetype->actionstate.actionreset.data[entityid]) && 
        dynamicarchetype->actionstate.actionactuated.data[entityid] == false) {
        dynamicarchetype->actionstate.actionactuated.data[entityid] = true;
        if (entitiestodamage.length > 0) {
            for (int i = 0; i < entitiestodamage.length; ++i) {
                damageApply(&dynamicarchetype->attribstate, entityid, entitiestodamage.data[i]);
            }
        }
    }
    Array_i32_destroy(arena, &entitiestodamage);
    arenaSetPos(arena, pos);
}

void damageApplyRadial(Arena *arena, DynamicArchetype *dynamicarchetype, i32 entityid) {
    void *pos = arenaGetPos(arena);
    // printf("execute: damageApplyRadial\n");
    Array_i32 entitiestodamage = {0};
    for (int i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        if (i != entityid) {
            if (isInsideRadius(&dynamicarchetype->gamestate, entityid, i, 3.f)) {
                Array_i32_append(arena, &entitiestodamage, i);
            }
        }
    }
    // log("entitiestodamage.length = %llu", entitiestodamage.length);
    if (entitiestodamage.length > 0) {
        if (dynamicarchetype->actionstate.actiontime.data[entityid] >= dynamicarchetype->actionstate.actionreset.data[entityid] && 
            dynamicarchetype->actionstate.actionactuated.data[entityid] == false) {
            dynamicarchetype->actionstate.actionactuated.data[entityid] = true;
            for (int i = 0; i < entitiestodamage.length; ++i) {
                i32 entityidtodamage = entitiestodamage.data[i];
                damageApply(&dynamicarchetype->attribstate, entityid, entityidtodamage);
            }
        }
    }
    Array_i32_destroy(arena, &entitiestodamage);
    arenaSetPos(arena, pos);
}

// action could come from stimulus or from `action` variable
// action here gets reset to zero
void damageProcessType(Arena *arena, DynamicArchetype *dynamicarchetype, i32 entityid, Action action) {
    switch (dynamicarchetype->actionstate.actionstatepayloads.data[entityid].actionstatefragments.data[action].damagetype) {
        case DamagePierce:
            damageApplyPierce(arena, dynamicarchetype);
        break;
        case DamageCleave:
            damageApplyCleaved(arena, dynamicarchetype, entityid);
        break;
        case DamageRadial:
            damageApplyRadial(arena, dynamicarchetype, entityid);
        break;
        case DamageCount:
            __debugbreak();
        break;
        default:
            // printf("default: %d\n", dynamicarchetype->actionstate.actionstatepayloads.data[entityid].actionstatefragments.data[action].damagetype);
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

void gamestateStaticInitialize() {
    printTimingStart();
    const char *filename = "resources/level_00.csv";
    FILE *fileinput;
    struct bstrList *lines;
    bstring b;
    if (NULL != (fileinput = fopen(filename, "r"))) {
        b = bread((bNread) fread, fileinput);
        fclose(fileinput);
        if (NULL != (lines = bsplit(b, '\n'))) {
            for (int i = 0; i < lines->qty - 1; ++i) { // -1 coz extra line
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
                    i32 entityid = entityDataAdd(&ground_archetype->entitydata); 
                    // printf("entityid = %d\n", entityid);
                    ground_archetype->gfxstate.vaos.data[entityid] = MeshDataArray[resource_mesh_ground].vao; 
                    ground_archetype->gfxstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_ground].indices_count; 
                    ground_archetype->gfxstate.shaderPrograms.data[entityid] = ShaderDataArray[resource_shader_light]; 
                    ground_archetype->gfxstate.textures.data[entityid] = TexDataArray[resource_tex_checkerfloor]; 
                    ground_archetype->gfxstate.positions.data[entityid] = (vec3s){x, y, z}; 
                } else if (strcmp(name, "wall") == 0) {
                    i32 entityid = entityDataAdd(&staticarchetype->entitydata);
                    staticarchetype->gamestate.positions.data[entityid] = (vec3s){x, y, z};
                    staticarchetype->gamestate.scales.data[entityid] = (vec3s){1.f, 1.f, 1.f};
                    staticarchetype->gamestate.speeds.data[entityid] = .0f;
                    staticarchetype->gamestate.shapes.data[entityid] = shape_box;
                    staticarchetype->dbgstate.vaos.data[entityid] = MeshDataArray[resource_mesh_square].vao;
                    staticarchetype->dbgstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_square].indices_count;
                    staticarchetype->dbgstate.shaderPrograms.data[entityid] = ShaderDataArray[resource_shader_debug];
                    staticarchetype->dbgstate.textures.data[entityid] = TexDataArray[resource_tex_white];
                    staticarchetype->gfxstate.vaos.data[entityid] = MeshDataArray[resource_mesh_wall].vao;
                    staticarchetype->gfxstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_wall].indices_count;
                    staticarchetype->gfxstate.shaderPrograms.data[entityid] = ShaderDataArray[resource_shader_light];
                    staticarchetype->gfxstate.textures.data[entityid] = TexDataArray[resource_tex_checker];
                } else if (strcmp(name, "angel") == 0) {
                    i32 entityid = entityDataAdd(&staticarchetype->entitydata);
                    staticarchetype->gamestate.positions.data[entityid] = (vec3s){x, y, z};
                    staticarchetype->gamestate.scales.data[entityid] = (vec3s){1.f, 1.f, 1.f};
                    staticarchetype->gamestate.speeds.data[entityid] = .0f;
                    staticarchetype->gamestate.shapes.data[entityid] = shape_circle;
                    staticarchetype->dbgstate.vaos.data[entityid] = MeshDataArray[resource_mesh_circle].vao;
                    staticarchetype->dbgstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_circle].indices_count;
                    staticarchetype->dbgstate.shaderPrograms.data[entityid] = ShaderDataArray[resource_shader_debug];
                    staticarchetype->dbgstate.textures.data[entityid] = TexDataArray[resource_tex_white];
                    staticarchetype->gfxstate.vaos.data[entityid] = MeshDataArray[resource_mesh_angel].vao;
                    staticarchetype->gfxstate.idxcounts.data[entityid] = MeshDataArray[resource_mesh_angel].indices_count;
                    staticarchetype->gfxstate.shaderPrograms.data[entityid] = ShaderDataArray[resource_shader_light];
                    staticarchetype->gfxstate.textures.data[entityid] = TexDataArray[resource_tex_angel];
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
    printTimingStart();
    modelSkinLoad(&memory->permanent, &ModelSkinDataArray[resource_meshskin_g], "resources/charac.fbx");
    printTimingEnd("charac.fbx");
    printTimingStart();
    modelSkinLoad(&memory->permanent, &ModelSkinDataArray[resource_meshskin_d], "resources/enemy.fbx");
    printTimingEnd("enemy.fbx");

    // load animations
    // MapIterator_BoneInfo itboneinfomap = MapIterator_BoneInfo_create(&importedmodelskin->meshes.data->boneinfomap);
    // while (MapIterator_BoneInfo_next(&itboneinfomap)) {
    //     printf("key = %s, id = %d,  val = {\n%f, %f, %f, %f,\n%f, %f, %f, %f,\n%f, %f, %f, %f,\n%f, %f, %f, %f}\n", itboneinfomap.key, itboneinfomap.val.id,
    //         itboneinfomap.val.offset.m00, itboneinfomap.val.offset.m01, itboneinfomap.val.offset.m02, itboneinfomap.val.offset.m03, 
    //         itboneinfomap.val.offset.m10, itboneinfomap.val.offset.m11, itboneinfomap.val.offset.m12, itboneinfomap.val.offset.m13, 
    //         itboneinfomap.val.offset.m20, itboneinfomap.val.offset.m21, itboneinfomap.val.offset.m22, itboneinfomap.val.offset.m23, 
    //         itboneinfomap.val.offset.m30, itboneinfomap.val.offset.m31, itboneinfomap.val.offset.m32, itboneinfomap.val.offset.m33);
    // }
    printTimingStart();
    // BUG: the fragility of the animation system is starting to rear its ugly head...
    // since we are using assimp, the logic doesn't really pick up all the bones in `meshSkinSetupRender()`
    // but the animation system does `animationInitialize()` picks up all the bones...
    // we'll just use that for now, which creates a dependency on actually having an animation per skinned mesh
    // we should completely re-implement the animation system in a custom format or debug the current one
    // setup GPU data
    meshSkinSetupRender(&ModelSkinDataArray[0].meshes.data[0]);
    meshSkinSetupRender(&ModelSkinDataArray[1].meshes.data[0]);
    // extract animation information with complete boneinfomap
    AnimationDataArray[resource_anim_idle] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_g], "resources/idle.fbx");
    AnimationDataArray[resource_anim_run] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_g], "resources/run.fbx");
    AnimationDataArray[resource_anim_main] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_g], "resources/swipe.fbx");
    AnimationDataArray[resource_anim_swipeslow] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_g], "resources/swipeslow.fbx");
    AnimationDataArray[resource_anim_powerslow] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_g], "resources/powerslow.fbx");
    AnimationDataArray[resource_anim_shout] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_g], "resources/bash.fbx");
    AnimationDataArray[resource_anim_magic] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_g], "resources/impale.fbx");
    AnimationDataArray[resource_anim_trait] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_g], "resources/trait.fbx");
    AnimationDataArray[resource_anim_power] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_g], "resources/power.fbx");
    AnimationDataArray[resource_anim_dash] = animationInitialize(&memory->permanent, &ModelSkinDataArray[resource_meshskin_g], "resources/dash.fbx");
    printTimingEnd("animations");

    // load static meshes
    printTimingStart();
    // i32 m[] = {resource_mesh_circle, resource_mesh_box, resource_mesh_wall, resource_mesh_pig, resource_mesh_crag};
    MeshDataArray[resource_mesh_circle] = MeshDataInitialize(circle);
    MeshDataArray[resource_mesh_box] = MeshDataInitialize(box);
    MeshDataArray[resource_mesh_square] = MeshDataInitialize(square);
    MeshDataArray[resource_mesh_wall] = MeshDataInitialize(wall);
    MeshDataArray[resource_mesh_pig] = MeshDataInitialize(pig);
    MeshDataArray[resource_mesh_crag] = MeshDataInitialize(crag);
    MeshDataArray[resource_mesh_column] = MeshDataInitialize(column);
    MeshDataArray[resource_mesh_ground] = MeshDataInitialize(ground);
    MeshDataArray[resource_mesh_angel] = MeshDataInitialize(angel);
    MeshDataArray[resource_mesh_sprite] = MeshDataInitialize(sprite);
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

    // load textures
    printTimingStart();
    njinTexture texture = {};
    // textureCook(&texture, "resources/Ganfaul_specular.jpg");
    // textureLoad(&texture, "resources/Ganfaul_specular.jpg", &TexDataArray[resource_tex_GanfaulSpec]);
    // textureCreate(&TexDataArray[resource_tex_GanfaulSpec], "resources/Ganfaul_specular.jpg");
    textureProcess(&texture, "resources/enemy_diffuse_128.jpg", &TexDataArray[resource_tex_GanfaulDiff]);
    // textureProcess(&texture, "resources/GanfaulHuman_diffuse_256.jpg", &TexDataArray[resource_tex_GanfaulHumanDiff]);
    textureProcess(&texture, "resources/hero_diffuse_128.jpg", &TexDataArray[resource_tex_GanfaulHumanDiff]);
    textureProcess(&texture, "resources/Ganfaul_specular_256.jpg", &TexDataArray[resource_tex_GanfaulSpec]);
    // textureProcess(&texture, "resources/CragColor.jpg", &TexDataArray[resource_tex_CragColor]);
    // textureProcess(&texture, "resources/CragColor2.jpg", &TexDataArray[resource_tex_CragColor2]);
    // textureProcess(&texture, "resources/CragSpec.jpg", &TexDataArray[resource_tex_CragSpec]);
    textureProcess(&texture, "resources/stone_desat_128.jpg", &TexDataArray[resource_tex_stone]);
    textureProcess(&texture, "resources/white.jpg", &TexDataArray[resource_tex_white]);
    textureProcess(&texture, "resources/black.jpg", &TexDataArray[resource_tex_black]);
    textureProcess(&texture, "resources/checkerfloor_mini.jpg", &TexDataArray[resource_tex_checkerfloor]);
    textureProcess(&texture, "resources/checker.jpg", &TexDataArray[resource_tex_checker]);
    textureProcess(&texture, "resources/checkerfloorSpec.jpg", &TexDataArray[resource_tex_checkerSpec]);
    textureProcess(&texture, "resources/angel_diffuse_128.jpg", &TexDataArray[resource_tex_angel]);
    textureProcess(&texture, "resources/angel_specular_128.jpg", &TexDataArray[resource_tex_angelSpec]);
    textureProcess(&texture, "resources/angel_specular_128.jpg", &TexDataArray[resource_tex_angelSpec]);
    textureProcess(&texture, "resources/button_trait.jpg", &TexDataArray[resource_gui_button_trait]);
    textureProcess(&texture, "resources/button_attack.jpg", &TexDataArray[resource_gui_button_attack]);
    textureProcess(&texture, "resources/button_power.jpg", &TexDataArray[resource_gui_button_power]);
    textureProcess(&texture, "resources/button_special.jpg", &TexDataArray[resource_gui_button_special]);
    textureProcess(&texture, "resources/button_defense.jpg", &TexDataArray[resource_gui_button_defense]);
    textureProcess(&texture, "resources/button_ultimate.jpg", &TexDataArray[resource_gui_button_ultimate]);
    textureProcess(&texture, "resources/button_Blink_29_icon.jpg", &TexDataArray[resource_gui_button_dash]);
    textureProcess(&texture, "resources/button_Degen_Aura_icon.jpg", &TexDataArray[resource_gui_button_interact]);
    // textureProcess(&texture, "resources/squab_diffuse.jpg", &TexDataArray[resource_tex_squabDiff]);
    printTimingEnd("textures");

    // load shaders
    printTimingStart();
    shaderCreate(&ShaderDataArray[resource_shader_gui].id, "resources/gui.vert.glsl", "resources/gui.frag.glsl");
    ShaderDataArray[resource_shader_gui].uniforms = *Map_u32_create(&memory->permanent);
    ShaderDataArray[resource_shader_gui].name = "gui";
    shaderCreate(&ShaderDataArray[resource_shader_unlit].id, "resources/unlit.vert.glsl", "resources/unlit.frag.glsl");
    ShaderDataArray[resource_shader_unlit].uniforms = *Map_u32_create(&memory->permanent);
    ShaderDataArray[resource_shader_unlit].name = "unlit";
    shaderCreate(&ShaderDataArray[resource_shader_light].id, "resources/light.vert.glsl", "resources/light.frag.glsl");
    ShaderDataArray[resource_shader_light].uniforms = *Map_u32_create(&memory->permanent);
    ShaderDataArray[resource_shader_light].name = "light";
    shaderCreate(&ShaderDataArray[resource_shader_skin].id, "resources/skin.vert.glsl", "resources/skin.frag.glsl");
    ShaderDataArray[resource_shader_skin].uniforms = *Map_u32_create(&memory->permanent);
    ShaderDataArray[resource_shader_skin].name = "skin";
    shaderCreate(&ShaderDataArray[resource_shader_debug].id, "resources/dbg.vert", "resources/dbg.frag");
    ShaderDataArray[resource_shader_debug].uniforms = *Map_u32_create(&memory->permanent);
    ShaderDataArray[resource_shader_debug].name = "dbg";
    shaderCreate(&ShaderDataArray[resource_shader_action].id, "resources/action.vert.glsl", "resources/action.frag.glsl");
    ShaderDataArray[resource_shader_action].uniforms = *Map_u32_create(&memory->permanent);
    ShaderDataArray[resource_shader_action].name = "action";
    // texture units config
    glUseProgram(ShaderDataArray[resource_shader_debug].id);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_debug], "utexture"), 0);
    glUseProgram(ShaderDataArray[resource_shader_light].id);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "material.diffusemap"), 0);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "material.specularmap"), 1);
    glUseProgram(ShaderDataArray[resource_shader_skin].id);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.diffusemap"), 0);
    glUniform1i(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.specularmap"), 1);
    printTimingEnd("shaders");

    // load archetypes into memory
    staticarchetype = staticArchetypeAlloc(&memory->permanent, MaxEntityAllocCount + MaxEntityAllocCount);
    dynamicarchetype = dynamicArchetypeAlloc(&memory->permanent, MaxEntityAllocCount);
    ground_archetype = groundArchetypeAlloc(&memory->permanent, MaxEntityAllocCount + MaxEntityAllocCount);
    lightarchetype = lightArchetypeAlloc(&memory->permanent, MaxEntityAllocCount);
    guibarsarchetype = guibarsArchetypeAlloc(&memory->permanent, MaxEntityAllocCount);
    guibuttonsarchetype = guibuttonsArchetypeAlloc(&memory->permanent, MaxEntityAllocCount);

    // skin geometry accessor allocation
    finalbonesmatricesaccessor = bfromcstralloc(128, "");
    emptystring = bfromcstr("");

    // dynamic archetype entity id generate
    EntityHero = entityDataAdd(&dynamicarchetype->entitydata);
    for (i32 i = 1; i < dynamic_entities_to_alloc; ++i) { // start from 1 coz player already alloc'd above ^
        i32 EntityIndex = entityDataAdd(&dynamicarchetype->entitydata);
    }
    for (i32 i = 0; i < dynamic_entities_to_alloc; ++i) {
        dynamicarchetype->actionstate.animators.data[i] = animatorInitialize(&memory->permanent, &AnimationDataArray[resource_anim_idle]);
    }
    for (i32 i = 0; i < ButtonCount; ++i) {
        entityDataAdd(&guibuttonsarchetype->entitydata);
    }
}

void gamestateDynamicInitialize() {
        backgroundcolor = (vec3s) {.x = 0.f, .y = 0.f, .z = 0.f};

        guibuttonsarchetype->guibuttonsstate.textures.data[0] = TexDataArray[resource_gui_button_trait];
        guibuttonsarchetype->guibuttonsstate.textures.data[1] = TexDataArray[resource_gui_button_attack];
        guibuttonsarchetype->guibuttonsstate.textures.data[2] = TexDataArray[resource_gui_button_power];
        guibuttonsarchetype->guibuttonsstate.textures.data[3] = TexDataArray[resource_gui_button_special];
        guibuttonsarchetype->guibuttonsstate.textures.data[4] = TexDataArray[resource_gui_button_defense];
        guibuttonsarchetype->guibuttonsstate.textures.data[5] = TexDataArray[resource_gui_button_ultimate];
        guibuttonsarchetype->guibuttonsstate.textures.data[6] = TexDataArray[resource_gui_button_dash];
        guibuttonsarchetype->guibuttonsstate.textures.data[7] = TexDataArray[resource_gui_button_interact];

        gpubuffer_buttons_max_state[ButtonTrait] = 10.f;
        gpubuffer_buttons_max_state[ButtonAttack] = .1f;
        gpubuffer_buttons_max_state[ButtonPower] = 10.f;
        gpubuffer_buttons_max_state[ButtonSpecial] = 10.f;
        gpubuffer_buttons_max_state[ButtonDefense] = 10.f;
        gpubuffer_buttons_max_state[ButtonUltimate] = 10.f;
        gpubuffer_buttons_max_state[ButtonDash] = 3.f;
        gpubuffer_buttons_max_state[ButtonInteract] = 3.f;

        for (i32 i = 0; i < MaxEntityAllocCount; i++) {
            dynamicarchetype->actionstate.canmove.data[i] = true;
            dynamicarchetype->actionstate.canrotate.data[i] = true;
        }

        // hero
        // EntityHero = entityDataAdd(&dynamicarchetype->entitydata);
            dynamicarchetype->gamestate.positions.data[EntityHero] = (vec3s){0.f, 0.f, 0.f};
            dynamicarchetype->gamestate.scales.data[EntityHero] = (vec3s){.5f, .5f, .5f};
            // dynamicarchetype->gamestate.scales.data[EntityHero] = (vec3s){1.f, 1.f, 1.f};
            dynamicarchetype->gamestate.speeds.data[EntityHero] = 6.f;
            dynamicarchetype->gamestate.shapes.data[EntityHero] = shape_circle;
            dynamicarchetype->dbgstate.vaos.data[EntityHero] = MeshDataArray[resource_mesh_circle].vao;
            dynamicarchetype->dbgstate.idxcounts.data[EntityHero] = MeshDataArray[resource_mesh_circle].indices_count;
            dynamicarchetype->dbgstate.shaderPrograms.data[EntityHero] = ShaderDataArray[resource_shader_debug];
            dynamicarchetype->dbgstate.textures.data[EntityHero] = TexDataArray[resource_tex_white];

            dynamicarchetype->gfxskinstate.modelskins.data[EntityHero] = ModelSkinDataArray[resource_meshskin_g];
            dynamicarchetype->gfxskinstate.skinnedmeshid.data[EntityHero] = resource_meshskin_g;
            dynamicarchetype->gfxskinstate.shaderPrograms.data[EntityHero] = ShaderDataArray[resource_shader_light];
            dynamicarchetype->gfxskinstate.textures.data[EntityHero] = TexDataArray[resource_tex_GanfaulHumanDiff];

            dynamicarchetype->attribstate.health.data[EntityHero] = 1000.f;
            dynamicarchetype->attribstate.maxhealth.data[EntityHero] = 1000.f;
            dynamicarchetype->attribstate.damage.data[EntityHero] = 34.f;
            dynamicarchetype->attribstate.alive.data[EntityHero] = true;

            dynamicarchetype->actionstate.actionactuated.data[EntityHero] = false;
            dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = false;
            dynamicarchetype->actionstate.actioninflight.data[EntityHero] = false;
            dynamicarchetype->actionstate.actiontime.data[EntityHero] = 0.f;
            dynamicarchetype->actionstate.actionreset.data[EntityHero] = animationGetFrames(&AnimationDataArray[resource_anim_main]) * .5f;
            dynamicarchetype->actionstate.animationtime.data[EntityHero] = 0.f;
            dynamicarchetype->actionstate.animationreset.data[EntityHero] = animationGetFrames(&AnimationDataArray[resource_anim_main]);
            dynamicarchetype->actionstate.canmove.data[EntityHero] = false;
            dynamicarchetype->actionstate.animstateinitialized.data[EntityHero] = StateIdle;
            dynamicarchetype->actionstate.animstates.data[EntityHero] = StateIdle;
            // dynamicarchetype->actionstate.animators.data[EntityHero] = animatorInitialize(&memory->permanent, &AnimationDataArray[resource_anim_idle]);
            dynamicarchetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionMain] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_main], false, false, DamageCleave);
            dynamicarchetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionSpecial] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_magic], false, false, DamageCleave);
            dynamicarchetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionDefense] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageCleave);
            dynamicarchetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionDash] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_dash], false, false, DamageNone);
            dynamicarchetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionPower] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_power], false, false, DamageCleave);
            dynamicarchetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionTrait] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_trait], false, false, DamageNone);
            dynamicarchetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionUltimate] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_trait], false, false, DamageRadial);
            dynamicarchetype->actionstate.actionstatepayloads.data[EntityHero].actionstatefragments.data[ActionInteract] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);

        printTimingStart();
        f32 xpos[3] = {-2.f, 0.f, 4.f};
        f32 z = 2.f;
        for (i32 i = 1; i < dynamic_entities_to_alloc; ++i) { // start from 1 coz player already alloc'd above ^
            // i32 EntityIndex = entityDataAdd(&dynamicarchetype->entitydata);
            i32 EntityIndex = i;
                dynamicarchetype->gamestate.positions.data[EntityIndex] = (vec3s){xpos[i % 3], 0.f, z};
                dynamicarchetype->gamestate.scales.data[EntityIndex] = (vec3s){.5f, .5f, .5f};
                dynamicarchetype->gamestate.speeds.data[EntityIndex] = 1.f;
                dynamicarchetype->gamestate.shapes.data[EntityIndex] = shape_circle;
                dynamicarchetype->dbgstate.vaos.data[EntityIndex] = MeshDataArray[resource_mesh_circle].vao;
                dynamicarchetype->dbgstate.idxcounts.data[EntityIndex] = MeshDataArray[resource_mesh_circle].indices_count;
                dynamicarchetype->dbgstate.shaderPrograms.data[EntityIndex] = ShaderDataArray[resource_shader_debug]; 
                dynamicarchetype->dbgstate.textures.data[EntityIndex] = TexDataArray[resource_tex_white]; 
                dynamicarchetype->gfxskinstate.modelskins.data[EntityIndex] = ModelSkinDataArray[resource_meshskin_d]; 
                dynamicarchetype->gfxskinstate.skinnedmeshid.data[EntityIndex] = resource_meshskin_d;
                dynamicarchetype->gfxskinstate.shaderPrograms.data[EntityIndex] = ShaderDataArray[resource_shader_light]; 
                dynamicarchetype->gfxskinstate.textures.data[EntityIndex] = TexDataArray[resource_tex_GanfaulDiff]; 
                dynamicarchetype->attribstate.health.data[EntityIndex] = 100.f; 
                dynamicarchetype->attribstate.maxhealth.data[EntityIndex] = 100.f; 
                dynamicarchetype->attribstate.damage.data[EntityIndex] = 10.f; 
                dynamicarchetype->attribstate.alive.data[EntityIndex] = true; 
                dynamicarchetype->actionstate.actionactuated.data[EntityIndex] = false; 
                dynamicarchetype->actionstate.actionstimulus.data[EntityIndex] = false;
                dynamicarchetype->actionstate.actioninflight.data[EntityIndex] = false;
                dynamicarchetype->actionstate.actiontime.data[EntityIndex] = 0.f; 
                dynamicarchetype->actionstate.actionreset.data[EntityIndex] = animationGetFrames(&AnimationDataArray[resource_anim_main]) * .5f; 
                dynamicarchetype->actionstate.animationtime.data[EntityIndex] = 0.f; 
                dynamicarchetype->actionstate.animationreset.data[EntityIndex] = animationGetFrames(&AnimationDataArray[resource_anim_main]);
                dynamicarchetype->actionstate.canmove.data[EntityIndex] = false;
                dynamicarchetype->actionstate.animstateinitialized.data[EntityIndex] = StateIdle;
                dynamicarchetype->actionstate.animstates.data[EntityIndex] = StateIdle;
                // dynamicarchetype->actionstate.animators.data[EntityIndex] = animatorInitialize(&memory->permanent, &AnimationDataArray[resource_anim_idle]);
                dynamicarchetype->actionstate.actionstatepayloads.data[EntityIndex].actionstatefragments.data[ActionMain] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_powerslow], false, false, DamagePierce);
                dynamicarchetype->actionstate.actionstatepayloads.data[EntityIndex].actionstatefragments.data[ActionSpecial] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
                dynamicarchetype->actionstate.actionstatepayloads.data[EntityIndex].actionstatefragments.data[ActionDefense] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
                dynamicarchetype->actionstate.actionstatepayloads.data[EntityIndex].actionstatefragments.data[ActionDash] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
                dynamicarchetype->actionstate.actionstatepayloads.data[EntityIndex].actionstatefragments.data[ActionPower] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
                dynamicarchetype->actionstate.actionstatepayloads.data[EntityIndex].actionstatefragments.data[ActionTrait] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
                dynamicarchetype->actionstate.actionstatepayloads.data[EntityIndex].actionstatefragments.data[ActionUltimate] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
                dynamicarchetype->actionstate.actionstatepayloads.data[EntityIndex].actionstatefragments.data[ActionInteract] = actionstatefragmentInitialize(AnimationDataArray[resource_anim_shout], false, false, DamageNone);
            if (i % 3 == 0) {
                z += 2.f;
            }
        }
        printTimingEnd("config entities");


        light_dir = (vec3s) {0.2f, -1.0f, -0.3f};
        light_dir_amb = (vec3s) {0.7f, 0.9f, 1.0f}; light_dir_amb = glms_vec3_scale(light_dir_amb, 0.5f);
        light_dir_dif = (vec3s) {1.0f, 0.9f, 0.6f}; light_dir_dif = glms_vec3_scale(light_dir_dif, 0.75f);
        light_dir_spc = (vec3s) {1.0f, 1.0f, 1.0f}; light_dir_spc = glms_vec3_scale(light_dir_spc, 0.75f);

        light_pt_pos0 = (vec3s) {4.f, 3.f, 4.f};
        EntityLight0 = gfxStateInit(&lightarchetype->entitydata, &lightarchetype->gfxstate, light_pt_pos0, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, resource_mesh_box, resource_shader_unlit, resource_tex_white);
        light_pt_pos1 = (vec3s) {-4.f, 3.f, 4.f};
        EntityLight1 = gfxStateInit(&lightarchetype->entitydata, &lightarchetype->gfxstate, light_pt_pos1, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, resource_mesh_box, resource_shader_unlit, resource_tex_white);
        light_pt_pos2 = (vec3s) {1.f, 3.f, -1.f};
        EntityLight2 = gfxStateInit(&lightarchetype->entitydata, &lightarchetype->gfxstate, light_pt_pos2, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, resource_mesh_box, resource_shader_unlit, resource_tex_white);
        light_pt_pos3 = (vec3s) {-1.f, 3.f, -1.f};
        EntityLight3 = gfxStateInit(&lightarchetype->entitydata, &lightarchetype->gfxstate, light_pt_pos3, (vec3s) {0.f, 0.f, 0.f}, (vec3s) {.2f, .2f, .2f}, resource_mesh_box, resource_shader_unlit, resource_tex_white);


        for (int i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
            dynamicarchetype->gfxskinstate.models.data[i] = glms_mat4_identity();
        }
        for (int i = 0; i < staticarchetype->entitydata.entitycount; ++i) {
            staticarchetype->gfxstate.models.data[i] = glms_mat4_identity();
        }
        for (int i = 0; i < guibarsarchetype->entitydata.entitycount; ++i) {
            guibarsarchetype->guibarsstate.models.data[i] = glms_mat4_identity();
        }
        for (i32 i = 0; i < ButtonCount; ++i) {
            guibuttonsarchetype->guibuttonsstate.models.data[i] = glms_mat4_identity();
        }

        // MVP
        view = glms_mat4_identity();
        proj = glms_mat4_identity();

        guiview = glms_mat4_identity();
        guiproj = glms_mat4_identity();
        guimodel = glms_mat4_identity();

        guibarsarchetype->entitydata.entitycount = dynamic_entities_to_alloc;

        // gridUpdateEntities(dynamicarchetype, gridcellsize);
        // MapIterator_Array_i32 griditerator = MapIterator_Array_i32_create(grid);
        // while (MapIterator_Array_i32_next(&griditerator)) {
        //     const char *name = griditerator.key;
        //     i32 *data = griditerator.val.data;
        //     u64 border = griditerator.val.border;
        //     u64 id = griditerator.val.length;
        //     printf("arr = %p, %llu, %llu\n", data, border, id);
        // }

        printf("njin::dynamicarchetype.entitycount = %d\n", dynamicarchetype->entitydata.entitycount);
        printf("njin::staticarchetype.entitycount = %d\n", staticarchetype->entitydata.entitycount);
        printf("njin::states initialization::complete\n");
        puts("");
}

void gameUpdateAndRender(GameMemory *memory, GameClocks gameclocks, GameInput *input, GameViewport gameviewport, Log *gamelog) {
    //---------------------------------------------------------------------------------------------------
    // $init
    //---------------------------------------------------------------------------------------------------
    if (!memory->initialized) {
        memory->initialized = true;
        resourceLoad(memory);
        gamestateStaticInitialize();
        gamestateDynamicInitialize();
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

    proj = glms_perspective(glm_rad(20.f), cast(f32, gameviewport.width) / cast(f32, gameviewport.height), 0.1f, 100.f);
    // proj = glms_ortho(0.f, cast(f32, gameviewport.width), 0.f, cast(f32, gameviewport.height), 0.1f, 100.f);


    //--------------------------------------------------------------------------------------------------- 
    // $input
    //--------------------------------------------------------------------------------------------------- 
    // run only on index zero (which is keyboard)
    dynamicarchetype->gamestate.velocities.data[EntityHero].x = 0.f;
    dynamicarchetype->gamestate.velocities.data[EntityHero].z = 0.f;
    const f32 speed = dynamicarchetype->gamestate.speeds.data[EntityHero];
    // controllerindex[0] is keyboard, 1..4 is controllers
    for (i32 controllerindex = 1; controllerindex < sizeofarray(input->Controllers); ++controllerindex) {
        if (input->Controllers[controllerindex].IsAnalogue && input->Controllers[controllerindex].IsConnected) {
            // attackstimulus[EntityHero] = input->Controllers[controllerindex].RightShoulder.EndedDown;
            vec3s rotated_input = (vec3s){input->Controllers[controllerindex].StickAverage.x, 0.f, input->Controllers[controllerindex].StickAverage.z};
            // log("{%f, %f, %f}", rotated_input.x, rotated_input.y, rotated_input.z);
            rotated_input.z *= -1.f;
            rotated_input = glms_vec3_rotate(rotated_input, glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
            // dynamicarchetype->gamestate.velocities.data[EntityHero].x = input->Controllers[controllerindex].StickAverage.x * speed;
            // dynamicarchetype->gamestate.velocities.data[EntityHero].z = input->Controllers[controllerindex].StickAverage.z * speed;
            dynamicarchetype->gamestate.velocities.data[EntityHero].x = rotated_input.x * speed * gameclocks.deltatime;
            dynamicarchetype->gamestate.velocities.data[EntityHero].z = rotated_input.z * speed * gameclocks.deltatime;
        }
    }
    // this would have to be remapped to WASD if different buttons are to be used on the controller
    if (input->Controllers[0].Left.EndedDown) {
        dynamicarchetype->gamestate.velocities.data[EntityHero].x = -speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Right.EndedDown) {
        dynamicarchetype->gamestate.velocities.data[EntityHero].x = speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Up.EndedDown) {
        dynamicarchetype->gamestate.velocities.data[EntityHero].z = -speed * gameclocks.deltatime;
    }
    if (input->Controllers[0].Down.EndedDown) {
        dynamicarchetype->gamestate.velocities.data[EntityHero].z = speed * gameclocks.deltatime;
    }
    // BUG: fix this to work with controller, maybe switch between kb/ctrlr mode or just make two separate modes that we switch between
    // dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = input->Controllers[0].RightShoulder.EndedDown;

    dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = ActionNone;
    // mouse
    if (input->MouseButtons[mouse_left].EndedDown) {
        dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = ActionMain;
    }
    if (input->MouseButtons[mouse_right].EndedDown) {
        dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = ActionPower;
    }
    // keyboard/controller
    if (AllInputControllersKeyBoolTest(RightShoulder)) { // R
        dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = ActionUltimate;
    } 
    if (AllInputControllersKeyBoolTest(LeftShoulder)) { // Q
        dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = ActionTrait;
    } 
    if (AllInputControllersKeyBoolTest(A)) { // Space
        dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = ActionDash;
    } 
    if (AllInputControllersKeyBoolTest(B)) { // LShift
        dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = ActionDefense;
    } 
    if (AllInputControllersKeyBoolTest(X)) { // LeftClick
        dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = ActionMain;
    } 
    if (AllInputControllersKeyBoolTest(Y)) { // E
        dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = ActionSpecial;
    } 
    if (AllInputControllersKeyBoolTest(Back)) {
        gamestateDynamicInitialize();
    }
    if (AllInputControllersKeyAnalogueTest(LeftTrigger)) {
        dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = ActionInteract;
    }
    if (AllInputControllersKeyAnalogueTest(RightTrigger)) {
    // if (input->Controllers[1].RightTrigger > 0) {
        dynamicarchetype->actionstate.actionstimulus.data[EntityHero] = ActionPower;
    }
    // log(gamelog, "LeftTrigger = %d\n", input->Controllers[0].LeftTrigger);
    // log(gamelog, "RightTrigger = %d\n", input->Controllers[0].RightTrigger);
    // in case of keyboard input for movement
    if (glms_vec3_norm(dynamicarchetype->gamestate.velocities.data[EntityHero]) > 0.f && 
            (input->Controllers[0].Left.EndedDown || input->Controllers[0].Right.EndedDown || input->Controllers[0].Up.EndedDown || input->Controllers[0].Down.EndedDown)) {
        dynamicarchetype->gamestate.velocities.data[EntityHero] = glms_vec3_rotate(dynamicarchetype->gamestate.velocities.data[EntityHero], glm_rad(45.f), (vec3s){0.f, 1.f, 0.f});
    }
    // log("%f, %f, %f", dynamicarchetype->gamestate.velocities.data[0].x, dynamicarchetype->gamestate.velocities.data[0].y, dynamicarchetype->gamestate.velocities.data[0].z);

    //--------------------------------------------------------------------------------------------------- 
    // $update
    //--------------------------------------------------------------------------------------------------- 

    // ai
    //---------------------------------------------------------------------------------------------------
    //// // result = amplitude * sin(period * (x + phase)) + vertical
    //// f32 period = (2.f * Pi) / 8;
    //// f32 result = sin(gameclocks.timeelapsed * 0.001 * period) * dynamicarchetype->gamestate.speeds.data[EntityEnemy0] * gameclocks.deltatime;
    //// dynamicarchetype->gamestate.velocities.data[EntityEnemy0].x = result;
    //// // printf("result = %f\n", result);
    //// // printf("timeel= %llu\n", gameclocks.timeelapsed);
    //// // printf("EntityHero vel = {%f, %f, %f}\n", dynamicarchetype->gamestate.velocities.data[EntityHero].x, gamestate->velocities.data[EntityHero].y, gamestate->velocities.data[EntityHero].z);
    //// // rot += 0.1f;
    //// static f32 val;
    //// val += 1.0f;
    //// // dynamicarchetype->gamestate.rotations.data[EntityEnemy0].x = glm_rad(val);
    //// // dynamicarchetype->gamestate.rotations.data[EntityEnemy0].y = glm_rad(val);
    //// // dynamicarchetype->gamestate.rotations.data[EntityEnemy0].z = glm_rad(val);
    for (i32 i = 1; i < dynamicarchetype->entitydata.entitycount; ++i) {
        vec3s heropos = dynamicarchetype->gamestate.positions.data[EntityHero];
        vec3s enemypos = dynamicarchetype->gamestate.positions.data[i];
        vec3s tohero = glms_vec3_sub(heropos, enemypos);
        f32 dist = glms_vec3_norm(tohero);
        vec3s dir = glms_vec3_normalize(tohero);
        if (dist < 10.f) {
            dynamicarchetype->gamestate.velocities.data[i] = dir;
            if (dist < 2.f) {
                dynamicarchetype->actionstate.actionstimulus.data[i] = ActionMain;
            } else {
                dynamicarchetype->actionstate.actionstimulus.data[i] = ActionNone;
            }
        }
    }

    // dynamicarchetype->actionstate.actionstimulus.data[EntityEnemy2] = true;

    // $statemachine
    //---------------------------------------------------------------------------------------------------
    // log(gamelog, "attackstimulus[EntityHero] = %d", dynamicarchetype->actionstate.actionstimulus.data[EntityHero]);
    // log(gamelog, "attackinflightbuffer[EntityHero] = %d", dynamicarchetype->actionstate.actioninflight.data[EntityHero]);
    // log(gamelog, "animationtime[EntityHero] = %f", dynamicarchetype->actionstate.animationtime.data[EntityHero]);
    // log(gamelog, "actiontime[EntityHero] = %f", dynamicarchetype->actionstate.actiontime.data[EntityHero]);
    // log(gamelog, "attackactuated[EntityHero] = %d", dynamicarchetype->actionstate.actionactuated.data[EntityHero]);
    // log(gamelog, "animationduration[EntityHero] = %f", dynamicarchetype->actionstate.animationreset.data[EntityHero]);
    // log(gamelog, "animationduration[punch] %f", AnimationDataArray[resource_anim_main].duration);
    // log(gamelog, "animationduration[idle] %f", AnimationDataArray[resource_anim_idle].duration);
    // log(gamelog, "animationduration[shout] %f", animationShout->duration);
    for (int i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        // $statmachineinputs
        f32 const speed = glms_vec3_norm(glms_vec3_normalize(dynamicarchetype->gamestate.velocities.data[i]));
        // log(gamelog, "speed[%d] = %f", i, speed);
        if (speed == 0.f && dynamicarchetype->actionstate.actioninflight.data[i] == ActionNone) {
            dynamicarchetype->actionstate.animstates.data[i] = StateIdle;
            dynamicarchetype->actionstate.actionstates.data[i] = ActionNone;
        }
        if (speed > 0.f && dynamicarchetype->actionstate.actioninflight.data[i] == ActionNone) {
            dynamicarchetype->actionstate.animstates.data[i] = StateRun;
            dynamicarchetype->actionstate.actionstates.data[i] = ActionNone;
        }
        if (dynamicarchetype->actionstate.actionstimulus.data[i] > ActionNone) {
            // dynamicarchetype->actionstate.animstates.data[i] = StateAction;
            // dynamicarchetype->actionstate.actionstates.data[i] = dynamicarchetype->actionstate.actionstimulus.data[i];
            switch (dynamicarchetype->actionstate.actionstimulus.data[i]) {
                case ActionMain: {
                    if (dynamicarchetype->actionstate.actionmaincooldown.data[i] == 0.f) {
                        dynamicarchetype->actionstate.animstates.data[i] = StateAction;
                        dynamicarchetype->actionstate.actionstates.data[i] = dynamicarchetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionSpecial: {
                    if (dynamicarchetype->actionstate.actionspecialcooldown.data[i] == 0.f) {
                        dynamicarchetype->actionstate.animstates.data[i] = StateAction;
                        dynamicarchetype->actionstate.actionstates.data[i] = dynamicarchetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionDefense: {
                    if (dynamicarchetype->actionstate.actiondefensecooldown.data[i] == 0.f) {
                        dynamicarchetype->actionstate.animstates.data[i] = StateAction;
                        dynamicarchetype->actionstate.actionstates.data[i] = dynamicarchetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionDash: {
                    if (dynamicarchetype->actionstate.actiondashcooldown.data[i] == 0.f) {
                        dynamicarchetype->actionstate.animstates.data[i] = StateAction;
                        dynamicarchetype->actionstate.actionstates.data[i] = dynamicarchetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionPower: {
                    if (dynamicarchetype->actionstate.actionpowercooldown.data[i] == 0.f) {
                        dynamicarchetype->actionstate.animstates.data[i] = StateAction;
                        dynamicarchetype->actionstate.actionstates.data[i] = dynamicarchetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionTrait: {
                    if (dynamicarchetype->actionstate.actiontraitcooldown.data[i] == 0.f) {
                        dynamicarchetype->actionstate.animstates.data[i] = StateAction;
                        dynamicarchetype->actionstate.actionstates.data[i] = dynamicarchetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionInteract: {
                    if (dynamicarchetype->actionstate.actioninteractcooldown.data[i] == 0.f) {
                        dynamicarchetype->actionstate.animstates.data[i] = StateAction;
                        dynamicarchetype->actionstate.actionstates.data[i] = dynamicarchetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                case ActionUltimate: {
                    if (dynamicarchetype->actionstate.actionultimatecooldown.data[i] == 0.f) {
                        dynamicarchetype->actionstate.animstates.data[i] = StateAction;
                        dynamicarchetype->actionstate.actionstates.data[i] = dynamicarchetype->actionstate.actionstimulus.data[i];
                    }
                } break;
                default: {
                } break;
            }
        }
        // $animationstatmachine
        switch (dynamicarchetype->actionstate.animstates.data[i]) {
            case StateIdle: {
                if (dynamicarchetype->actionstate.animstateinitialized.data[i] != StateIdle) {
                    dynamicarchetype->actionstate.animstateinitialized.data[i] = StateIdle;
                    dynamicarchetype->actionstate.animators.data[i].currentanimation = &AnimationDataArray[resource_anim_idle];
                    dynamicarchetype->actionstate.animators.data[i].currentanimationtime = AnimationDataArray[resource_anim_idle].duration;
                }
                dynamicarchetype->actionstate.canmove.data[i] = true;
                dynamicarchetype->actionstate.canrotate.data[i] = true;
                // log("[%d]state:idle          ", i);
            } break;
            case StateRun: {
                if (dynamicarchetype->actionstate.animstateinitialized.data[i] != StateRun) {
                    dynamicarchetype->actionstate.animstateinitialized.data[i] = StateRun;
                    dynamicarchetype->actionstate.animators.data[i].currentanimation = &AnimationDataArray[resource_anim_run];
                    dynamicarchetype->actionstate.animators.data[i].currentanimationtime = AnimationDataArray[resource_anim_run].duration;
                }
                dynamicarchetype->actionstate.canmove.data[i] = true;
                dynamicarchetype->actionstate.canrotate.data[i] = true;
                // log("[%d]state:run           ", i);
           } break;
            case StateAction: {
                if (dynamicarchetype->actionstate.animstateinitialized.data[i] != StateAction) {
                    dynamicarchetype->actionstate.animstateinitialized.data[i] = StateAction;
                    switch (dynamicarchetype->actionstate.actionstimulus.data[i]) {
                        case ActionMain: {
                            if (dynamicarchetype->actionstate.actionmaincooldown.data[i] == 0.f) {
                                dynamicarchetype->actionstate.actionstates.data[i] = ActionMain;
                                actionstateIntegrate(i, &dynamicarchetype->actionstate, ActionMain);
                                dynamicarchetype->actionstate.actionmaincooldown.data[i] = gpubuffer_buttons_max_state[ButtonAttack];
                                // note(ibrahim): speed = 0 in case action needs to stop pushing
                                // dynamicarchetype->gamestate.speeds.data[i] = 0.f;
                            }
                            // dynamicarchetype->actionstate.actionstates.data[i] = ActionMain;
                            // actionstateIntegrate(i, &dynamicarchetype->actionstate, ActionMain);
                            // log("[%d]actionstate:actionprimary ", i);
                        } break;
                        case ActionSpecial: {
                            if (dynamicarchetype->actionstate.actionspecialcooldown.data[i] == 0.f) {
                                dynamicarchetype->actionstate.actionstates.data[i] = ActionSpecial;
                                actionstateIntegrate(i, &dynamicarchetype->actionstate, ActionSpecial);
                                dynamicarchetype->actionstate.actionspecialcooldown.data[i] = gpubuffer_buttons_max_state[ButtonSpecial];
                            }
                            // dynamicarchetype->actionstate.actionstates.data[i] = ActionSpecial;
                            // actionstateIntegrate(i, &dynamicarchetype->actionstate, ActionSpecial);
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDefense: {
                            if (dynamicarchetype->actionstate.actiondefensecooldown.data[i] == 0.f) {
                                dynamicarchetype->actionstate.actionstates.data[i] = ActionDefense;
                                actionstateIntegrate(i, &dynamicarchetype->actionstate, ActionDefense);
                                dynamicarchetype->actionstate.actiondefensecooldown.data[i] = gpubuffer_buttons_max_state[ButtonDefense];
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionDash: {
                            if (dynamicarchetype->actionstate.actiondashcooldown.data[i] == 0.f) {
                                // printf("I just executed actiondashcooldown!");
                                dynamicarchetype->actionstate.actionstates.data[i] = ActionDash;
                                actionstateIntegrate(i, &dynamicarchetype->actionstate, ActionDash);
                                dynamicarchetype->actionstate.actiondashcooldown.data[i] = gpubuffer_buttons_max_state[ButtonDash];
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionPower: {
                            if (dynamicarchetype->actionstate.actionpowercooldown.data[i] == 0.f) {
                                dynamicarchetype->actionstate.actionstates.data[i] = ActionPower;
                                actionstateIntegrate(i, &dynamicarchetype->actionstate, ActionPower);
                                dynamicarchetype->actionstate.actionpowercooldown.data[i] = gpubuffer_buttons_max_state[ButtonPower];
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionTrait: {
                            if (dynamicarchetype->actionstate.actiontraitcooldown.data[i] == 0.f) {
                                dynamicarchetype->actionstate.actionstates.data[i] = ActionTrait;
                                actionstateIntegrate(i, &dynamicarchetype->actionstate, ActionTrait);
                                dynamicarchetype->actionstate.actiontraitcooldown.data[i] = gpubuffer_buttons_max_state[ButtonTrait];
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionInteract: {
                            if (dynamicarchetype->actionstate.actioninteractcooldown.data[i] == 0.f) {
                                dynamicarchetype->actionstate.actionstates.data[i] = ActionInteract;
                                actionstateIntegrate(i, &dynamicarchetype->actionstate, ActionInteract);
                                dynamicarchetype->actionstate.actioninteractcooldown.data[i] = 10.f;
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionUltimate: {
                            if (dynamicarchetype->actionstate.actionultimatecooldown.data[i] == 0.f) {
                                dynamicarchetype->actionstate.actionstates.data[i] = ActionUltimate;
                                actionstateIntegrate(i, &dynamicarchetype->actionstate, ActionUltimate);
                                dynamicarchetype->actionstate.actionultimatecooldown.data[i] = gpubuffer_buttons_max_state[ButtonUltimate];
                            }
                            // log("[%d]actionstate:actionsecondary", i);
                        } break;
                        case ActionNone: {
                            dynamicarchetype->actionstate.actionstates.data[i] = ActionNone;
                            // warning! test this case
                            // dynamicarchetype->actionstate.actionstates.data[i] = ActionNone;
                            // log("[%d]actionstate:actionnone    ", i);
                        } break;
                        default: {
                        } break;
                    }
                }
                dynamicarchetype->actionstate.actioninflight.data[i] = dynamicarchetype->actionstate.actionstates.data[i];
                // log(gamelog, "[%d]state:action        ", i);
            } break;
            default: {
            } break;
        }
    }

    // $advancetimers
    //---------------------------------------------------------------------------------------------------
    // for (int i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
    //     if (dynamicarchetype->actionstate.actioninflight.data[i] > ActionNone) {
    //         dynamicarchetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
    //         dynamicarchetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
    //     }
    // }

    for (int i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        switch (dynamicarchetype->actionstate.actioninflight.data[i]) {
            case ActionNone: {
            } break;
            case ActionMain: {
                // if (dynamicarchetype->actionstate.actionmaincooldown.data[i] == 0.f) {
                    dynamicarchetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamicarchetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionSpecial: {
                // if (dynamicarchetype->actionstate.actionspecialcooldown.data[i] == 0.f) {
                    dynamicarchetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamicarchetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionDefense: {
                // if (dynamicarchetype->actionstate.actiondefensecooldown.data[i] == 0.f) {
                    dynamicarchetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamicarchetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionDash: {
                // if (dynamicarchetype->actionstate.actiondashcooldown.data[i] == 0.f) {
                    dynamicarchetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamicarchetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionPower: {
                // if (dynamicarchetype->actionstate.actionpowercooldown.data[i] == 0.f) {
                    dynamicarchetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamicarchetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionTrait: {
                // if (dynamicarchetype->actionstate.actiontraitcooldown.data[i] == 0.f) {
                    dynamicarchetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamicarchetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionUltimate: {
                // if (dynamicarchetype->actionstate.actionultimatecooldown.data[i] == 0.f) {
                    dynamicarchetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamicarchetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
            case ActionInteract: {
                // if (dynamicarchetype->actionstate.actioninteractcooldown.data[i] == 0.f) {
                    dynamicarchetype->actionstate.animationtime.data[i] += gameclocks.deltatime;
                    dynamicarchetype->actionstate.actiontime.data[i] += gameclocks.deltatime;
                // }
            } break;
        }
    }


    log(gamelog, "state:action[%d]        ", dynamicarchetype->actionstate.actionstates.data[0]);
    log(gamelog, "main = %f", dynamicarchetype->actionstate.actionmaincooldown.data[0]);
    log(gamelog, "special = %f", dynamicarchetype->actionstate.actionspecialcooldown.data[0]);
    log(gamelog, "defense = %f", dynamicarchetype->actionstate.actiondefensecooldown.data[0]);
    log(gamelog, "dash = %f", dynamicarchetype->actionstate.actiondashcooldown.data[0]);
    log(gamelog, "power = %f", dynamicarchetype->actionstate.actionpowercooldown.data[0]);
    log(gamelog, "trait = %f", dynamicarchetype->actionstate.actiontraitcooldown.data[0]);
    log(gamelog, "ultimate = %f", dynamicarchetype->actionstate.actionultimatecooldown.data[0]);
    log(gamelog, "interact = %f", dynamicarchetype->actionstate.actioninteractcooldown.data[0]);
    for (int i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        dynamicarchetype->actionstate.actionmaincooldown.data[i]  = glm_clamp(dynamicarchetype->actionstate.actionmaincooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonAttack]);
        dynamicarchetype->actionstate.actionspecialcooldown.data[i] = glm_clamp(dynamicarchetype->actionstate.actionspecialcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonSpecial]);
        dynamicarchetype->actionstate.actiondefensecooldown.data[i] = glm_clamp(dynamicarchetype->actionstate.actiondefensecooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDefense]);
        dynamicarchetype->actionstate.actiondashcooldown.data[i] = glm_clamp(dynamicarchetype->actionstate.actiondashcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonDash]);
        dynamicarchetype->actionstate.actionpowercooldown.data[i] = glm_clamp(dynamicarchetype->actionstate.actionpowercooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonPower]);
        dynamicarchetype->actionstate.actiontraitcooldown.data[i] = glm_clamp(dynamicarchetype->actionstate.actiontraitcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonTrait]);
        dynamicarchetype->actionstate.actionultimatecooldown.data[i] = glm_clamp(dynamicarchetype->actionstate.actionultimatecooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonUltimate]);
        dynamicarchetype->actionstate.actioninteractcooldown.data[i] = glm_clamp(dynamicarchetype->actionstate.actioninteractcooldown.data[i] - gameclocks.deltatime, 0.f, gpubuffer_buttons_max_state[ButtonInteract]);
    }

    // $damage
    //---------------------------------------------------------------------------------------------------
    for (i32 i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        if (dynamicarchetype->actionstate.actioninflight.data[i] > ActionNone) {
            damageProcessType(&memory->permanent, dynamicarchetype, i, dynamicarchetype->actionstate.actioninflight.data[i]);
        }
    }

    // if (dynamicarchetype->actionstate.actioninflight.data[EntityHero] == ActionMain) {
    //     printf("hero is action main\n");
    //     __debugbreak();
    // }

    // $reset
    //---------------------------------------------------------------------------------------------------
    for (int i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        if (dynamicarchetype->actionstate.animationtime.data[i] >= dynamicarchetype->actionstate.animationreset.data[i]) {
            dynamicarchetype->actionstate.animationtime.data[i] = 0.f;
            dynamicarchetype->actionstate.actioninflight.data[i] = ActionNone;
            dynamicarchetype->actionstate.actiontime.data[i] = 0.f;
            dynamicarchetype->actionstate.actionactuated.data[i] = false;
        }
        if ((dynamicarchetype->actionstate.actiontime.data[i] >= dynamicarchetype->actionstate.actionreset.data[i])) {
            dynamicarchetype->actionstate.actiontime.data[i] = 0.f;
            // dynamicarchetype->actionstate.actionactuated.data[i] = false;
        }
    }
    log(gamelog, "EntityHero: actionstates: %d", dynamicarchetype->actionstate.actionstates.data[EntityHero]);
    log(gamelog, "EntityHero: actionstimulus: %d", dynamicarchetype->actionstate.actionstimulus.data[EntityHero]);
    log(gamelog, "EntityHero: actioninflight: %d", dynamicarchetype->actionstate.actioninflight.data[EntityHero]);
    log(gamelog, "EntityHero: actionactuated: %d", dynamicarchetype->actionstate.actionactuated.data[EntityHero]);
    log(gamelog, "EntityHero: animationtime: %f", dynamicarchetype->actionstate.animationtime.data[EntityHero]);
    log(gamelog, "EntityHero: animationreset: %f", dynamicarchetype->actionstate.animationreset.data[EntityHero]);
    log(gamelog, "EntityHero: actiontime: %f", dynamicarchetype->actionstate.actiontime.data[EntityHero]);
    log(gamelog, "EntityHero: actionreset: %f", dynamicarchetype->actionstate.actionreset.data[EntityHero]);
    log(gamelog, "EntityHero: currentanimationtime: %f", dynamicarchetype->actionstate.animators.data[EntityHero].currentanimationtime);

    // $death
    //---------------------------------------------------------------------------------------------------
    // log("health[EntityHero] = %f", dynamicarchetype->attribstate.health.data[EntityHero]);
    // log("health[EntityEnemy0] = %f", dynamicarchetype->attribstate.health.data[1]);
    // log("health[EntityEnemy1] = %f", dynamicarchetype->attribstate.health.data[2]);
    // log("health[EntityEnemy2] = %f", dynamicarchetype->attribstate.health.data[3]);
    for (int i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        // printf("health[%d] = %f\n", i, dynamicarchetype->attribstate.health.data[i]);
        if (dynamicarchetype->attribstate.health.data[i] == 0.f) {
            dynamicarchetype->gamestate.positions.data[i] = (vec3s){1000.f, 1000.f, 1000.f};
        }
    }

    // $integration
    //---------------------------------------------------------------------------------------------------
    for (int i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        if (dynamicarchetype->actionstate.canmove.data[i]) {
            dynamicarchetype->gamestate.velocities.data[i] = glms_vec3_normalize(dynamicarchetype->gamestate.velocities.data[i]);
            // printf("delta = %f\n", gameclocks.deltatime);
            // printf("speed = %f\n", dynamicarchetype->gamestate.speeds.data[i]);
            // printf("speed x delta = %f\n", dynamicarchetype->gamestate.speeds.data[i] * gameclocks.deltatime);
            dynamicarchetype->gamestate.velocities.data[i] = glms_vec3_scale(dynamicarchetype->gamestate.velocities.data[i], dynamicarchetype->gamestate.speeds.data[i] * gameclocks.deltatime);
            dynamicarchetype->gamestate.positions.data[i] = glms_vec3_add(dynamicarchetype->gamestate.positions.data[i], dynamicarchetype->gamestate.velocities.data[i]);
        }
        if (dynamicarchetype->actionstate.canrotate.data[i]) {
            gameStateSetAngleToVelocity(&dynamicarchetype->gamestate, i);
        }
        if (dynamicarchetype->actionstate.actioninflight.data[i] == ActionDash) {
        }
    }

    // log(gamelog, "EntityHero velocity = %f, %f, %f", dynamicarchetype->gamestate.velocities.data[EntityHero].x, dynamicarchetype->gamestate.velocities.data[EntityHero].y, dynamicarchetype->gamestate.velocities.data[EntityHero].z);
    // log(gamelog, "EntityHero rotation = %f, %f, %f", dynamicarchetype->gamestate.rotations.data[EntityHero].x, dynamicarchetype->gamestate.rotations.data[EntityHero].y, dynamicarchetype->gamestate.rotations.data[EntityHero].z);
    if (dynamicarchetype->actionstate.actionstates.data[EntityHero] == ActionDash) {
        vec3s dashdirection = (vec3s){0.f, 0.f, 1.f};
        dashdirection = glms_vec3_rotate(dashdirection, dynamicarchetype->gamestate.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dashdirection = glms_vec3_normalize(dashdirection);
        dashdirection = glms_vec3_scale(dashdirection, gameclocks.deltatime * 10.f);
        dynamicarchetype->gamestate.positions.data[EntityHero] = glms_vec3_add(dynamicarchetype->gamestate.positions.data[EntityHero], dashdirection);
    }
    if (dynamicarchetype->actionstate.actionstates.data[EntityHero] == ActionSpecial) {
        vec3s dashdirection = (vec3s){0.f, 0.f, 1.f};
        dashdirection = glms_vec3_rotate(dashdirection, dynamicarchetype->gamestate.rotations.data[EntityHero].y, (vec3s){0.f, 1.f, 0.f});
        dashdirection = glms_vec3_normalize(dashdirection);
        dashdirection = glms_vec3_scale(dashdirection, gameclocks.deltatime * 10.f);
        dynamicarchetype->gamestate.positions.data[EntityHero] = glms_vec3_add(dynamicarchetype->gamestate.positions.data[EntityHero], dashdirection);
    }
    // dynamicarchetype->gamestate.rotations.data[EntityHero].y;

    // for (int i = 0; i < staticarchetype->entitydata.entitycount; ++i) {
    //     staticarchetype->gamestate.velocities.data[i] = glms_vec3_normalize(staticarchetype->gamestate.velocities.data[i]);
    //     staticarchetype->gamestate.velocities.data[i] = glms_vec3_scale(staticarchetype->gamestate.velocities.data[i], staticarchetype->gamestate.speeds.data[i] * gameclocks.deltatime);
    //     staticarchetype->gamestate.positions.data[i] = glms_vec3_add(staticarchetype->gamestate.positions.data[i], staticarchetype->gamestate.velocities.data[i]);
    // }

    // $collisions
    //---------------------------------------------------------------------------------------------------
    const i32 max_pass_count = 3;
    for (i32 pass = 0; pass < max_pass_count; ++pass) {
        for (i32 i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
            for (i32 j = 0; j < staticarchetype->entitydata.entitycount; ++j) {
                collide(&dynamicarchetype->gamestate, i, &staticarchetype->gamestate, j);
            }
        }
    }

#define BRUTEFORCE
#ifdef BRUTEFORCE
    logTimingStart();
    for (i32 pass = 0; pass < max_pass_count; ++pass) {
        for (i32 i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
            for (i32 j = 0; j < dynamicarchetype->entitydata.entitycount; ++j) {
                collideCirclesSystem(&dynamicarchetype->gamestate, i, &dynamicarchetype->gamestate, j);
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
    //     gridUpdateEntities(dynamicarchetype, gridcellsize);
    //     isinitialized = true;
    // }
    // log("grid timer = %f", gridtimer);
    // if (gridtimer == 0.f) {
    //     gridUpdateEntities(dynamicarchetype, gridcellsize);
    // }

    logTimingStart();
    gridUpdateEntities(dynamicarchetype, gridcellsize);
    MapIterator_Array_i32 griditerator = MapIterator_Array_i32_create(grid);
    while (MapIterator_Array_i32_next(&griditerator)) {
        for (i32 pass = 0; pass < max_pass_count; ++pass) {
            for (i32 i = 0; i < griditerator.val.length; ++i) {
                for (i32 j = 0; j < griditerator.val.length; ++j) {
                    // printf("iter'd hash result = %llu\n", griditerator.val.length);
                    collideCirclesSystem(&dynamicarchetype->gamestate, i, &dynamicarchetype->gamestate, j);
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
    view = glms_mat4_identity();
    mat4s cameramodel = glms_mat4_identity();
    view = glms_translate(view, (vec3s){0.f, 0.f, -30.f});
    view = glms_rotate(view, glm_rad(45.f), (vec3s){1.f, 0.f, 0.f});
    view = glms_rotate(view, glm_rad(-45.f), (vec3s){0.f, 1.f, 0.f});
    vec3s invpos = glms_vec3_scale(dynamicarchetype->gamestate.positions.data[EntityHero], -1.f);
    cameramodel = glms_translate(cameramodel, invpos);
    view = glms_mat4_mul(view, cameramodel);

    // $gui
    //---------------------------------------------------------------------------------------------------
    guiview = glms_mat4_identity();
    guiproj = glms_ortho(0.f, cast(f32, gameviewport.width), 0.f, cast(f32, gameviewport.height), 0.1f, 100.f);
    guiview = glms_translate(guiview, (vec3s){cast(f32, gameviewport.width) * .5f, cast(f32, gameviewport.height) * .5f, -.1f});
    for (i32 i = 0; i < 1; ++i) {
        // vec3s enemypos = dynamicarchetype->gamestate.positions.data[1];
        //---------------------------------------------------------------------------------------------------
        guimodel = glms_mat4_identity();
        // guimodel = glms_translate(guimodel, (vec3s){-.8f, -.8f, 0.f});
        guimodel = glms_translate(guimodel, (vec3s){0.f, 0.f, 0.f});
        guimodel = glms_rotate_x(guimodel, 0.f);
        guimodel = glms_rotate_y(guimodel, 0.f);
        guimodel = glms_rotate_z(guimodel, 0.f);
        guimodel = glms_scale(guimodel, (vec3s){10.f, 10.f, 10.f});
        // f32 hpscale = (dynamicarchetype->attribstate.health.data[EntityHero] / 1000.f) * .1f;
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
    for (i32 i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        dynamicarchetype->gfxskinstate.models.data[i] = glms_mat4_identity();
        dynamicarchetype->gfxskinstate.models.data[i] = glms_translate(dynamicarchetype->gfxskinstate.models.data[i], dynamicarchetype->gamestate.positions.data[i]);
        dynamicarchetype->gfxskinstate.models.data[i] = glms_rotate_x(dynamicarchetype->gfxskinstate.models.data[i], dynamicarchetype->gamestate.rotations.data[i].x);
        dynamicarchetype->gfxskinstate.models.data[i] = glms_rotate_y(dynamicarchetype->gfxskinstate.models.data[i], dynamicarchetype->gamestate.rotations.data[i].y);
        dynamicarchetype->gfxskinstate.models.data[i] = glms_rotate_z(dynamicarchetype->gfxskinstate.models.data[i], dynamicarchetype->gamestate.rotations.data[i].z);
        // dynamicarchetype->gfxskinstate.models.data[i] = glms_scale(dynamicarchetype->gfxskinstate.models.data[i], dynamicarchetype->gamestate.scales.data[i]);
        dynamicarchetype->gfxskinstate.models.data[i] = glms_scale(dynamicarchetype->gfxskinstate.models.data[i], (vec3s){.01f, .01f, .01f});
    }
    for (i32 i = 0; i < guibarsarchetype->entitydata.entitycount; ++i) {
        vec3s pos = dynamicarchetype->gamestate.positions.data[i];
        pos.y += 2.f;
        const f32 guiscalex = 0.5f;
        const f32 guiscaley = 0.05f;
        guibarsarchetype->guibarsstate.models.data[i] = glms_mat4_identity();
        guibarsarchetype->guibarsstate.models.data[i] = glms_translate(guibarsarchetype->guibarsstate.models.data[i], pos);
        guibarsarchetype->guibarsstate.models.data[i] = glms_rotate_z(guibarsarchetype->guibarsstate.models.data[i], glm_rad(0.f));
        guibarsarchetype->guibarsstate.models.data[i] = glms_rotate_y(guibarsarchetype->guibarsstate.models.data[i], glm_rad(45.f));
        guibarsarchetype->guibarsstate.models.data[i] = glms_rotate_x(guibarsarchetype->guibarsstate.models.data[i], glm_rad(-45.f));
        guibarsarchetype->guibarsstate.models.data[i] = glms_scale(guibarsarchetype->guibarsstate.models.data[i], (vec3s){guiscalex, guiscaley, 1.f});
    }
    for (i32 i = 0; i < guibuttonsarchetype->entitydata.entitycount; ++i) {
        // vec3s pos = dynamicarchetype->gamestate.positions.data[i];
        // vec3s pos = (vec3s){0.f};
        vec3s pos = dynamicarchetype->gamestate.positions.data[0];
        const f32 guiscalex = 0.5f;
        const f32 guiscaley = 0.5f;
        guibuttonsarchetype->guibuttonsstate.models.data[i] = glms_mat4_identity();
        guibuttonsarchetype->guibuttonsstate.models.data[i] = glms_translate(guibuttonsarchetype->guibuttonsstate.models.data[i], pos);
        guibuttonsarchetype->guibuttonsstate.models.data[i] = glms_rotate_z(guibuttonsarchetype->guibuttonsstate.models.data[i], glm_rad(0.f));
        guibuttonsarchetype->guibuttonsstate.models.data[i] = glms_rotate_y(guibuttonsarchetype->guibuttonsstate.models.data[i], glm_rad(45.f));
        guibuttonsarchetype->guibuttonsstate.models.data[i] = glms_rotate_x(guibuttonsarchetype->guibuttonsstate.models.data[i], glm_rad(-45.f));
        guibuttonsarchetype->guibuttonsstate.models.data[i] = glms_scale(guibuttonsarchetype->guibuttonsstate.models.data[i], (vec3s){guiscalex, guiscaley, 1.f});
    }
    for (i32 i = 0; i < guibuttonsarchetype->entitydata.entitycount; ++i) {
        f32 movement = -10.f;
        f32 increment = (f32)i * 3.f;
        guibuttonsarchetype->guibuttonsstate.models.data[i] = glms_translate(guibuttonsarchetype->guibuttonsstate.models.data[i], (vec3s){movement + increment, -8.f, 0.f});
    }
    // guibuttonsarchetype->guibuttonsstate.models.data[ButtonTrait] = glms_translate(guibuttonsarchetype->guibuttonsstate.models.data[ButtonTrait], (vec3s){-6.5f, -8.f, 0.f});
    // guibuttonsarchetype->guibuttonsstate.models.data[ButtonAttack] = glms_translate(guibuttonsarchetype->guibuttonsstate.models.data[ButtonAttack], (vec3s){-4.0f, -8.f, 0.f});
    // guibuttonsarchetype->guibuttonsstate.models.data[ButtonPower] = glms_translate(guibuttonsarchetype->guibuttonsstate.models.data[ButtonPower], (vec3s){-1.5f, -8.f, 0.f});
    // guibuttonsarchetype->guibuttonsstate.models.data[ButtonSpecial] = glms_translate(guibuttonsarchetype->guibuttonsstate.models.data[ButtonSpecial], (vec3s){1.5f, -8.f, 0.f});
    // guibuttonsarchetype->guibuttonsstate.models.data[ButtonDefense] = glms_translate(guibuttonsarchetype->guibuttonsstate.models.data[ButtonDefense], (vec3s){4.f, -8.f, 0.f});
    // guibuttonsarchetype->guibuttonsstate.models.data[ButtonUltimate] = glms_translate(guibuttonsarchetype->guibuttonsstate.models.data[ButtonUltimate], (vec3s){6.5f, -8.f, 0.f});
    // guibuttonsarchetype->guibuttonsstate.models.data[ButtonDash] = glms_translate(guibuttonsarchetype->guibuttonsstate.models.data[ButtonDash], (vec3s){-8.5f, -8.f, 0.f});
    // guibuttonsarchetype->guibuttonsstate.models.data[ButtonInteract] = glms_translate(guibuttonsarchetype->guibuttonsstate.models.data[ButtonInteract], (vec3s){-10.5f, -8.f, 0.f});
    // ButtonDash
    // ButtonInteract
#ifdef DEBUGRENDER
    for (i32 i = 0; i < 1; ++i) {
        tmodel = glms_mat4_identity();
        tmodel = glms_translate(tmodel, dynamicarchetype->gamestate.positions.data[EntityHero]);
        tmodel = glms_rotate_x(tmodel, dynamicarchetype->gamestate.rotations.data[EntityHero].x);
        tmodel = glms_rotate_y(tmodel, dynamicarchetype->gamestate.rotations.data[EntityHero].y);
        tmodel = glms_rotate_z(tmodel, dynamicarchetype->gamestate.rotations.data[EntityHero].z);
        tmodel = glms_scale(tmodel, (vec3s){1.f, 1.f, 1.f});
    }
    for (i32 i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        dynamicarchetype->dbgstate.models.data[i] = glms_mat4_identity();
        dynamicarchetype->dbgstate.models.data[i] = glms_translate(dynamicarchetype->dbgstate.models.data[i], dynamicarchetype->gamestate.positions.data[i]);
        dynamicarchetype->dbgstate.models.data[i] = glms_rotate_x(dynamicarchetype->dbgstate.models.data[i], dynamicarchetype->gamestate.rotations.data[i].x);
        dynamicarchetype->dbgstate.models.data[i] = glms_rotate_y(dynamicarchetype->dbgstate.models.data[i], dynamicarchetype->gamestate.rotations.data[i].y);
        dynamicarchetype->dbgstate.models.data[i] = glms_rotate_z(dynamicarchetype->dbgstate.models.data[i], dynamicarchetype->gamestate.rotations.data[i].z);
        dynamicarchetype->dbgstate.models.data[i] = glms_scale(dynamicarchetype->dbgstate.models.data[i], dynamicarchetype->gamestate.scales.data[i]);
    }
#endif
    // for (i32 i = 0; i < 1; ++i) {
    //     dynamicarchetype->gfxskinstate.models.data[i] = glms_mat4_identity();
    //     dynamicarchetype->gfxskinstate.models.data[i] = glms_translate(dynamicarchetype->gfxskinstate.models.data[i], dynamicarchetype->gamestate.positions.data[i]);
    //     dynamicarchetype->gfxskinstate.models.data[i] = glms_rotate_x(dynamicarchetype->gfxskinstate.models.data[i], dynamicarchetype->gamestate.rotations.data[i].x);
    //     dynamicarchetype->gfxskinstate.models.data[i] = glms_rotate_y(dynamicarchetype->gfxskinstate.models.data[i], dynamicarchetype->gamestate.rotations.data[i].y);
    //     dynamicarchetype->gfxskinstate.models.data[i] = glms_rotate_z(dynamicarchetype->gfxskinstate.models.data[i], dynamicarchetype->gamestate.rotations.data[i].z);
    //     dynamicarchetype->gfxskinstate.models.data[i] = glms_scale(dynamicarchetype->gfxskinstate.models.data[i], dynamicarchetype->gamestate.scales.data[i]);
    //     dynamicarchetype->dbgstate.models.data[i] = dynamicarchetype->gfxskinstate.models.data[i];
    // }
    for (i32 i = 0; i < staticarchetype->entitydata.entitycount; ++i) {
        staticarchetype->gfxstate.models.data[i] = glms_mat4_identity();
        staticarchetype->gfxstate.models.data[i] = glms_translate(staticarchetype->gfxstate.models.data[i], staticarchetype->gamestate.positions.data[i]);
        // staticarchetype->gfxstate.models.data[i] = glms_rotate_x(staticarchetype->gfxstate.models.data[i], staticarchetype->gamestate.rotations.data[i].x);
        // staticarchetype->gfxstate.models.data[i] = glms_rotate_y(staticarchetype->gfxstate.models.data[i], staticarchetype->gamestate.rotations.data[i].y);
        // staticarchetype->gfxstate.models.data[i] = glms_rotate_z(staticarchetype->gfxstate.models.data[i], staticarchetype->gamestate.rotations.data[i].z);
        staticarchetype->gfxstate.models.data[i] = glms_scale(staticarchetype->gfxstate.models.data[i], staticarchetype->gamestate.scales.data[i]);
        staticarchetype->dbgstate.models.data[i] = staticarchetype->gfxstate.models.data[i];
        // staticarchetype->gfxstate.models.data[i] = staticarchetype->gamestate.models.data[i];
    }
    for (i32 i = 0; i < ground_archetype->entitydata.entitycount; ++i) {
        ground_archetype->gfxstate.models.data[i] = glms_mat4_identity();
        ground_archetype->gfxstate.models.data[i] = glms_translate(ground_archetype->gfxstate.models.data[i], ground_archetype->gfxstate.positions.data[i]);
        // ground_archetype->gfxstate.models.data[i] = glms_rotate_x(ground_archetype->gfxstate.models.data[i], ground_archetype->gfxstate.rotations.data[i].x);
        // ground_archetype->gfxstate.models.data[i] = glms_rotate_y(ground_archetype->gfxstate.models.data[i], ground_archetype->gfxstate.rotations.data[i].y);
        // ground_archetype->gfxstate.models.data[i] = glms_rotate_z(ground_archetype->gfxstate.models.data[i], ground_archetype->gfxstate.rotations.data[i].z);
        // ground_archetype->gfxstate.models.data[i] = glms_scale(ground_archetype->gfxstate.models.data[i], ground_archetype->gfxstate.scales.data[i]);
        // ground_archetype->dbgstate.models.data[i] = ground_archetype->gfxstate.models.data[i];
        // ground_archetype->gfxstate.models.data[i] = ground_archetype->gfxstate.models.data[i];
    }
    for (i32 i = 0; i < lightarchetype->entitydata.entitycount; ++i) {
        lightarchetype->gfxstate.models.data[i] = glms_mat4_identity();
        // log("light archetype pos = %f, %f, %f", lightarchetype->gfxstate.positions.data[i].x, lightarchetype->gfxstate.positions.data[i].y, lightarchetype->gfxstate.positions.data[i].z);
        lightarchetype->gfxstate.models.data[i] = glms_translate(lightarchetype->gfxstate.models.data[i], lightarchetype->gfxstate.positions.data[i]);
        lightarchetype->gfxstate.models.data[i] = glms_rotate_x(lightarchetype->gfxstate.models.data[i], lightarchetype->gfxstate.rotations.data[i].x);
        lightarchetype->gfxstate.models.data[i] = glms_rotate_x(lightarchetype->gfxstate.models.data[i], lightarchetype->gfxstate.rotations.data[i].y);
        lightarchetype->gfxstate.models.data[i] = glms_rotate_x(lightarchetype->gfxstate.models.data[i], lightarchetype->gfxstate.rotations.data[i].z);
        lightarchetype->gfxstate.models.data[i] = glms_scale(lightarchetype->gfxstate.models.data[i], lightarchetype->gfxstate.scales.data[i]);
    }
    logTimingStart();
    for (i32 i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        animatorUpdateAnimation(&memory->permanent, &dynamicarchetype->actionstate.animators.data[i], &ModelSkinDataArray[dynamicarchetype->gfxskinstate.skinnedmeshid.data[i]].meshes.data[0], gameclocks.deltatime);
    }
    logTimingEnd(gamelog, "animatorUpdateAnimation");

    //--------------------------------------------------------------------------------------------------- 
    // $render
    //--------------------------------------------------------------------------------------------------- 
    glClearColor(backgroundcolor.x, backgroundcolor.y, backgroundcolor.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    // ropsCheckError_();
    // light config
    glUseProgram(ShaderDataArray[resource_shader_light].id);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].ambient"), 0.05f, 0.05f, 0.05f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].diffuse"), 0.6f, 0.0f, 0.0f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].specular"), 1.0f, 1.0f, 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[0].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].diffuse"), 0.6f, 0.0f, 0.0f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].specular"), 1.0f, 1.0f, 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[1].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.6f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].specular"), 1.0f, 1.0f, 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[2].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.6f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].specular"), 1.0f, 1.0f, 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "pointlights[3].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.direction"), light_dir.x, light_dir.y, light_dir.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.ambient"), light_dir_amb.x, light_dir_amb.y, light_dir_amb.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.diffuse"), light_dir_dif.x, light_dir_dif.y, light_dir_dif.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_light], "dirlight.specular"), light_dir_spc.x, light_dir_spc.y, light_dir_spc.z);

    glUseProgram(ShaderDataArray[resource_shader_skin].id);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].position"), light_pt_pos0.x, light_pt_pos0.y, light_pt_pos0.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].ambient"), 0.05f, 0.05f, 0.05f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].diffuse"), 0.6f, 0.0f, 0.0f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].specular"), 1.0f, 1.0f, 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[0].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].position"), light_pt_pos1.x, light_pt_pos1.y, light_pt_pos1.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].diffuse"), 0.6f, 0.0f, 0.0f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].specular"), 1.0f, 1.0f, 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[1].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].position"), light_pt_pos2.x, light_pt_pos2.y, light_pt_pos2.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].diffuse"), 0.0f, 0.0f, 0.6f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].specular"), 1.0f, 1.0f, 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[2].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].position"), light_pt_pos3.x, light_pt_pos3.y, light_pt_pos3.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].ambient"), 0.05f, 0.05f, 0.05f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].diffuse"), 0.0f, 0.0f, 0.6f); 
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].specular"), 1.0f, 1.0f, 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].constant"), 1.0f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].linear"), 0.09f);
    glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "pointlights[3].quadratic"), 0.032f);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.direction"), light_dir.x, light_dir.y, light_dir.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.ambient"), light_dir_amb.x, light_dir_amb.y, light_dir_amb.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.diffuse"), light_dir_dif.x, light_dir_dif.y, light_dir_dif.z);
    glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "dirlight.specular"), light_dir_spc.x, light_dir_spc.y, light_dir_spc.z);

    for (i32 i = 0; i < staticarchetype->entitydata.entitycount; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, staticarchetype->gfxstate.textures.data[i]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_black]);
        glUseProgram(staticarchetype->gfxstate.shaderPrograms.data[i].id);
        glUniform3f(shaderUniformGet(&memory->permanent, &staticarchetype->gfxstate.shaderPrograms.data[i], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &staticarchetype->gfxstate.shaderPrograms.data[i], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &staticarchetype->gfxstate.shaderPrograms.data[i], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &staticarchetype->gfxstate.shaderPrograms.data[i], "material.shininess"), 32.0f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->gfxstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &staticarchetype->gfxstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->gfxstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->gfxstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(staticarchetype->gfxstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, staticarchetype->gfxstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }

    for (i32 i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, dynamicarchetype->gfxskinstate.textures.data[i]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, dynamicarchetype->gfxskinstate.textures.data[i]);
        glUseProgram(ShaderDataArray[resource_shader_skin].id);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "material.shininess"), 32.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "viewpos"), view.m03, view.m13, view.m23);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "proj"), 1, GL_FALSE, &proj.m00);

        Array_mat4s transforms = dynamicarchetype->actionstate.animators.data[i].finalbonematrices;
        for (i32 k = 0; k < transforms.length; k++) {
            // printf("val[%d] = {\n%f, %f, %f, %f,\n%f, %f, %f, %f,\n%f, %f, %f, %f,\n%f, %f, %f, %f\n}\n", 
            //     k,
            //     transforms.data[k].m00, transforms.data[k].m01, transforms.data[k].m02, transforms.data[k].m03, 
            //     transforms.data[k].m10, transforms.data[k].m11, transforms.data[k].m12, transforms.data[k].m13, 
            //     transforms.data[k].m20, transforms.data[k].m21, transforms.data[k].m22, transforms.data[k].m23, 
            //     transforms.data[k].m30, transforms.data[k].m31, transforms.data[k].m32, transforms.data[k].m33
            // );
            itos(k, boneindexstringbuffer);
            bcatcstr(finalbonesmatricesaccessor, "finalBonesMatrices[");
            bcatcstr(finalbonesmatricesaccessor, boneindexstringbuffer);
            bcatcstr(finalbonesmatricesaccessor, "]");
            // printf("%s", bdata(finalbonesmatricesaccessor));
            glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], bdata(finalbonesmatricesaccessor)), 1, GL_FALSE, &transforms.data[k].m00);
            bassign(finalbonesmatricesaccessor, emptystring);
        }
        // printf("==end==\n");

        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_skin], "model"), 1, GL_FALSE, &dynamicarchetype->gfxskinstate.models.data[i].m00);
        glBindVertexArray(dynamicarchetype->gfxskinstate.modelskins.data[i].meshes.data[0].vao);
        glDrawElements(GL_TRIANGLES, dynamicarchetype->gfxskinstate.modelskins.data[i].meshes.data[0].indices.length, GL_UNSIGNED_INT, 0);
    }

    for (i32 i = 0; i < ground_archetype->entitydata.entitycount; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, ground_archetype->gfxstate.textures.data[i]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_checkerSpec]);
        glUseProgram(ground_archetype->gfxstate.shaderPrograms.data[i].id);
        glUniform3f(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[i], "material.ambient"), 0.7f, 0.9f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[i], "material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[i], "material.specular"), 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[i], "material.shininess"), 32.0f);
        glUniform3f(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[i], "viewpos"), view.m03, view.m13, view.m23);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &ground_archetype->gfxstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ground_archetype->gfxstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(ground_archetype->gfxstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, ground_archetype->gfxstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }

    for (i32 i = 0; i < lightarchetype->entitydata.entitycount; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, lightarchetype->gfxstate.textures.data[i]);
        glUseProgram(lightarchetype->gfxstate.shaderPrograms.data[i].id);
        glUniform4f(shaderUniformGet(&memory->permanent, &lightarchetype->gfxstate.shaderPrograms.data[i], "Color"), 1.0f, 1.0f, 1.0f, 1.0f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &lightarchetype->gfxstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &lightarchetype->gfxstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &lightarchetype->gfxstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &lightarchetype->gfxstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(lightarchetype->gfxstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, lightarchetype->gfxstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }

#ifdef DEBUGRENDER
    glDisable(GL_DEPTH_TEST);
    for (i32 i = 0; i < dynamicarchetype->entitydata.entitycount; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, dynamicarchetype->dbgstate.textures.data[i]);
        glUseProgram(dynamicarchetype->dbgstate.shaderPrograms.data[i].id);
        glUniform4f(shaderUniformGet(&memory->permanent, &dynamicarchetype->dbgstate.shaderPrograms.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        // glUniform4f(shaderUniformGet(&memory->permanent, &dynamicarchetype->dbgstate.shaderPrograms.data[i], "ColorNonExistent"), 0.0f, 1.0f, 0.0f, 1.0f);
        // ropsCheckError_();
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &dynamicarchetype->dbgstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &dynamicarchetype->dbgstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &dynamicarchetype->dbgstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &dynamicarchetype->dbgstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(dynamicarchetype->dbgstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, dynamicarchetype->dbgstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < staticarchetype->entitydata.entitycount; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, staticarchetype->dbgstate.textures.data[i]);
        glUseProgram(staticarchetype->dbgstate.shaderPrograms.data[i].id);
        glUniform4f(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &staticarchetype->dbgstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(staticarchetype->dbgstate.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, staticarchetype->dbgstate.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < 3; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, staticarchetype->dbgstate.textures.data[i]);
        glUseProgram(staticarchetype->dbgstate.shaderPrograms.data[i].id);
        glUniform4f(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "Color"), 1.0f, 0.0f, 1.0f, 1.0f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &tptsmodl[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(MeshDataArray[resource_mesh_box].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_box].indices_count, GL_UNSIGNED_INT, 0);
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);  
    for (i32 i = 0; i < 1; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        glUseProgram(ShaderDataArray[resource_shader_debug].id);
        glUniform4f(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "Color"), 1.0f, 0.0f, 1.0f, 0.3f);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "model"), 1, GL_FALSE, &tmodel.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &staticarchetype->dbgstate.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(MeshDataArray[resource_mesh_triangle].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_triangle].indices_count, GL_UNSIGNED_INT, 0);
    }
    glDisable(GL_BLEND);
#endif

    glDisable(GL_DEPTH_TEST);
    for (i32 i = 0; i < guibarsarchetype->entitydata.entitycount; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, TexDataArray[resource_tex_white]);
        glUseProgram(ShaderDataArray[resource_shader_gui].id);

        glUniform4f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "Color"), 1.0f, 0.0f, 0.0f, 1.0f);
        f32 hpscale = dynamicarchetype->attribstate.health.data[i] / dynamicarchetype->attribstate.maxhealth.data[i];
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "normalized_health"), hpscale);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "model"), 1, GL_FALSE, &guibarsarchetype->guibarsstate.models.data[i].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_gui], "proj"), 1, GL_FALSE, &proj.m00);

        glBindVertexArray(MeshDataArray[resource_mesh_sprite].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_sprite].indices_count, GL_UNSIGNED_INT, 0);
    }
    guibuttonCopyDataToGPUBuffer(dynamicarchetype, gpubuffer_buttons_state, ButtonCount);
    for (i32 i = 0; i < ButtonCount; ++i) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, guibuttonsarchetype->guibuttonsstate.textures.data[i]);
        glUseProgram(ShaderDataArray[resource_shader_action].id);

        glUniform4f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "Color"), 1.0f, 1.0f, 1.0f, 1.0f);
        glUniform1f(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "normalized_value"), gpubuffer_buttons_state[i] / gpubuffer_buttons_max_state[i]);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "model"), 1, GL_FALSE, &guibuttonsarchetype->guibuttonsstate.models.data[i].m00);
        // glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "model"), 1, GL_FALSE, &dynamicarchetype->gfxskinstate.models.data[EntityHero].m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(shaderUniformGet(&memory->permanent, &ShaderDataArray[resource_shader_action], "proj"), 1, GL_FALSE, &proj.m00);

        glBindVertexArray(MeshDataArray[resource_mesh_sprite].vao);
        glDrawElements(GL_TRIANGLES, MeshDataArray[resource_mesh_sprite].indices_count, GL_UNSIGNED_INT, 0);
    }
    glEnable(GL_DEPTH_TEST);

    return;
}
