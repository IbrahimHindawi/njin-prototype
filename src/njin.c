#include "njin.h"
#include "win32_njin.h"
#include <glad/gl.h>

#include "models/circle.h"
#include "models/box.h"
#include "models/wall.h"
#include "models/pig.h"
#include "models/crag.h"
#include "models/column.h"

//---------------------------------------------------------------------------------------------------
// console debug
//---------------------------------------------------------------------------------------------------
#define clearcodebuffersize 128
#define printfnln() printf("\n"); newlinecount += 1
#define log(...) printf(__VA_ARGS__); printfnln();

i32 newlinecount = 0;
char clearcodebuffer[clearcodebuffersize];
const char *prologue = "\033[";

void clear() {
    printf("\r");
    i32 prologue_len = strlen(prologue);
    memcpy(clearcodebuffer, prologue, prologue_len);
    i32 len = sprintf(clearcodebuffer + prologue_len, "%d", newlinecount);
    clearcodebuffer[prologue_len + len] = 'A';
    // printf("%d\n", newlinecount);
    // printf("%d\n", prologue_len + len + 1);
    printf("%s", clearcodebuffer);
    // printf("\033[3A");  // Move up 3 lines
    newlinecount = 0;
    memset(clearcodebuffer, 0, clearcodebuffersize);
    // printf("\033[u");
    // printf("\033[0J");  // Clear from cursor to end of screen
}

//---------------------------------------------------------------------------------------------------
// sops
//---------------------------------------------------------------------------------------------------
enum TexName {
    CragColor2_tex,
    stone_tex,
    white_tex,
    ntex
};
u32 TexDataArray[ntex];

enum ShaderName {
    simple_shader,
    dbg_shader,
    nshaders 
};
u32 ShaderDataArray[nshaders];

enum MeshName {
    circle_mesh,
    box_mesh,
    wall_mesh,
    pig_mesh,
    crag_mesh,
    column_mesh,
    nmeshes
};

structdef(MeshData) {
    f32 *vertices;
    u32 vertices_count;
    u32 *indices;
    u32 indices_count;
    u32 vao;
};
MeshData MeshDataArray[nmeshes];


void MeshVAOGen(MeshData *mesh_data) {
    u32 vbo = 0;
    u32 ebo = 0;

    glGenVertexArrays(1, &mesh_data->vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(mesh_data->vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh_data->vertices_count * sizeof(f32), mesh_data->vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh_data->indices_count * sizeof(i32), mesh_data->indices, GL_STATIC_DRAW);

    // pos
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(f32), (void*)0);
    glEnableVertexAttribArray(0);  

    // tex
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(f32), (void*)(sizeof(f32) * 3));
    glEnableVertexAttribArray(1);  

    // nor
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(f32), (void*)(sizeof(f32) * 6));
    glEnableVertexAttribArray(2);  
    return;
}

#define MeshDataInitialize(meshname) MeshDataInitialize_(meshname##_vertices, sizeofarray(meshname##_vertices), meshname##_indices, sizeofarray(meshname##_indices))
MeshData MeshDataInitialize_(f32 *vertices, u32 vertices_count, u32 *indices, u32 indices_count) {
    MeshData result = {0};
    result.vertices = vertices;
    result.vertices_count = vertices_count;
    result.indices = indices;
    result.indices_count = indices_count;
    MeshVAOGen(&result);
    return result;
}

//---------------------------------------------------------------------------------------------------
// shops
//---------------------------------------------------------------------------------------------------
void shaderCompileCheck(u32 shader) {
    int success;
    char info_log[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, 512, NULL, info_log);
        printf("shader compile error:\n%s", info_log);
    }
}

void shaderLinkCheck(u32 shader) {
    int success;
    char info_log[512];
    glGetProgramiv(shader, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shader, 512, NULL, info_log);
        printf("shader compile error:\n%s", info_log);
    }
    return;
}

u32 shaderCompile(const char* shader_source, GLenum shader_type) {
    u32 shader = glCreateShader(shader_type);
    glShaderSource(shader, 1, &shader_source, NULL);
    glCompileShader(shader);
    shaderCompileCheck(shader);
    return shader;
}

u32 shaderLink(u32 vertex_shader, u32 fragment_shader) {
    u32 shader_program = glCreateProgram();
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    glLinkProgram(shader_program);
    shaderLinkCheck(shader_program);
    return shader_program;
}

void shaderCreate(u32 *out_shader_id, const char *vertex_shader_path, const char *fragment_shader_path) {
    platformReadFile(vertex_shader_path);
    u32 vertex_shader = shaderCompile(fops_buffer, GL_VERTEX_SHADER);
    // printf("%s", fops_buffer);
    platformReadFile(fragment_shader_path);
    u32 fragment_shader = shaderCompile(fops_buffer, GL_FRAGMENT_SHADER);
    // printf("%s", fops_buffer);
    // shader_program = shaderLink(vertex_shader, fragment_shader);
    *out_shader_id = shaderLink(vertex_shader, fragment_shader);
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    return;
}

void textureCreate(u32 *texture, char *texture_path) {
    i32 width;
    i32 height;
    i32 nchannels;
    glGenTextures(1, texture);
    glBindTexture(GL_TEXTURE_2D, *texture);
    u8 *data = stbi_load(texture_path, &width, &height, &nchannels, 0);
    if (data) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    stbi_image_free(data);
    return;
}

//---------------------------------------------------------------------------------------------------
// physics
//---------------------------------------------------------------------------------------------------
enum Shape {
    circle_shape,
    box_shape,
    nshapes
};

void collideCircles(GameState *game_state, i32 entity_a, i32 entity_b) {
    // collisions
    f32 r0 = game_state->scales.data[entity_a].x;
    vec3s p0 = game_state->positions.data[entity_a];

    f32 r1 = game_state->scales.data[entity_b].x;
    vec3s p1 = game_state->positions.data[entity_b];

    vec3s p0p1 = glms_vec3_sub(p0, p1);
    f32 dist = glms_vec3_norm(p0p1);
    f32 r0r1 = r0 + r1;

    localpersist bool coll = false;
    if (dist < r0r1 && dist != 0.f) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // game_state->positions.data[entity_a] = glms_vec3_add(game_state->positions.data[entity_a], impulse_vec);
        game_state->velocities.data[entity_a] = glms_vec3_add(game_state->velocities.data[entity_a], impulse_vec);

        impulse_vec = glms_vec3_scale(impulse_vec, -1.f);
        game_state->velocities.data[entity_b] = glms_vec3_add(game_state->velocities.data[entity_b], impulse_vec);
        printf("%d, %f\n", coll, dist);
    } else {
        coll = false;
        printf("%d, %f\n", coll, dist);
    }
}

void collide_circles_single(GameState *game_state, i32 entity_a, i32 entity_b) {
    // collisions
    f32 r0 = game_state->scales.data[entity_a].x;
    vec3s p0 = game_state->positions.data[entity_a];

    f32 r1 = game_state->scales.data[entity_b].x;
    vec3s p1 = game_state->positions.data[entity_b];

    vec3s p0p1 = glms_vec3_sub(p0, p1);
    f32 dist = glms_vec3_norm(p0p1);
    f32 r0r1 = r0 + r1;

    localpersist bool coll = false;
    if (dist < r0r1 && dist != 0.f && entity_a != entity_b) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // update pos vs vel
        // game_state->velocities.data[entity_a] = glms_vec3_add(game_state->velocities.data[entity_a], impulse_vec);
        game_state->positions.data[entity_a] = glms_vec3_add(game_state->positions.data[entity_a], impulse_vec);

        // push vector
        impulse_vec = glms_vec3_scale(impulse_vec, -1.f);
        impulse_vec = glms_vec3_scale(impulse_vec, game_state->speeds.data[entity_b]);
        game_state->positions.data[entity_b] = glms_vec3_add(game_state->positions.data[entity_b], impulse_vec);
        // printf("%d, %f\n", coll, dist);
    } else {
        coll = false;
        // printf("%d, %f\n", coll, dist);
    }
}

void collideBoxesSystem(GameState *game_state, i32 entity_a, i32 entity_b) {
    // AABB
}

// a = circle, b = box
void collide_circles_boxes_single(GameState *game_state, i32 entity_a, i32 entity_b) {
    // printf("CB\n");
    f32 cx = game_state->positions.data[entity_a].x;
    f32 cy = game_state->positions.data[entity_a].y;
    f32 testx = cx;
    f32 testy = cy;
    f32 rx = game_state->positions.data[entity_b].x - game_state->scales.data[entity_b].x;
    f32 ry = game_state->positions.data[entity_b].y - game_state->scales.data[entity_b].y;
    f32 rw = game_state->scales.data[entity_b].x * 2.f;
    f32 rh = game_state->scales.data[entity_b].y * 2.f;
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
    f32 r0r1 = game_state->scales.data[entity_a].x * .5f + game_state->scales.data[entity_b].x * .5f;
    // printf("r0r1 = %f\n", r0r1);
    localpersist bool bccoll = false;
    if (dist <= game_state->scales.data[entity_a].x) {
        bccoll = true;
        // f32 impulse = r0r1 - dist + game_state->speeds.data[entity_a] * .5f;
        f32 impulse = r0r1 - dist;
        vec3s p0p1 = glms_vec3_sub(game_state->positions.data[entity_a], game_state->positions.data[entity_b]);
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        // vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // printf("np0p1 = {%f, %f, %f}\n", np0p1.x, np0p1.y, np0p1.z);
        vec3s ortho = (vec3s){0.f, 0.f, 0.f};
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
        // game_state->velocities.data[entity_a] = glms_vec3_add(game_state->velocities.data[entity_a], impulse_vec);
        game_state->positions.data[entity_a] = glms_vec3_add(game_state->positions.data[entity_a], impulse_vec);
        // printf("bccoll = %d\n", bccoll);
    } else {
        bccoll = false;
        // printf("bccoll = %d\n", bccoll);
    }
}

void collideCircleBoxesSystem(GameState *game_state_a, i32 entity_a, GameState *game_state_b, i32 entity_b) {
    f32 cx = game_state_a->positions.data[entity_a].x;
    f32 cy = game_state_a->positions.data[entity_a].y;
    f32 testx = cx;
    f32 testy = cy;
    f32 rx = game_state_b->positions.data[entity_b].x - game_state_b->scales.data[entity_b].x;
    f32 ry = game_state_b->positions.data[entity_b].y - game_state_b->scales.data[entity_b].y;
    f32 rw = game_state_b->scales.data[entity_b].x * 2.f;
    f32 rh = game_state_b->scales.data[entity_b].y * 2.f;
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
    f32 r0r1 = game_state_a->scales.data[entity_a].x * .5f + game_state_b->scales.data[entity_b].x * .5f;
    // printf("r0r1 = %f\n", r0r1);
    localpersist bool bccoll = false;
    if (dist <= game_state_a->scales.data[entity_a].x) {
        bccoll = true;
        // f32 impulse = r0r1 - dist + game_state->speeds.data[entity_a] * .5f;
        f32 impulse = r0r1 - dist;
        vec3s p0p1 = glms_vec3_sub(game_state_a->positions.data[entity_a], game_state_b->positions.data[entity_b]);
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        // vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // printf("np0p1 = {%f, %f, %f}\n", np0p1.x, np0p1.y, np0p1.z);
        vec3s ortho = (vec3s){0.f, 0.f, 0.f};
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
        // game_state->velocities.data[entity_a] = glms_vec3_add(game_state->velocities.data[entity_a], impulse_vec);
        game_state_a->positions.data[entity_a] = glms_vec3_add(game_state_a->positions.data[entity_a], impulse_vec);
        // printf("bccoll = %d\n", bccoll);
    } else {
        bccoll = false;
        // printf("bccoll = %d\n", bccoll);
    }
}

void collide(GameState *game_state_a, i32 entity_a, GameState *game_state_b, i32 entity_b) {
    u32 shape_a = game_state_a->shapes.data[entity_a];
    u32 shape_b = game_state_b->shapes.data[entity_b];
    if (shape_a == circle_shape && shape_b == circle_shape) {
        collideCirclesSystem(game_state_a, entity_a, game_state_b, entity_b);
    // } else if (shape_a == box_shape && shape_b == box_shape) {
        // collideBoxesSystem(game_state, entity_a, entity_b);
    } else if (shape_a == circle_shape && shape_b == box_shape) {
        collideCircleBoxesSystem(game_state_a, entity_a, game_state_b, entity_b);
    } else if (shape_a == box_shape && shape_b == circle_shape) {
        // collideCircleBoxesSystem(game_state_b, entity_b, game_state_a, entity_a);
    }
}

//---------------------------------------------------------------------------------------------------
// game state
//---------------------------------------------------------------------------------------------------
void gameStateSetAngleToVelocity(GameState *game_state, i32 entity) {
    // vec3s vel = (vec3s){input->Controllers[0].StickAverage.x, 0.f, 0.f};
    // vec3s b = (vec3s){0.f, input->Controllers[0].StickAverage.y, 0.f};
    // vec3s vel = (vec3s){ input->Controllers[1].StickAverage.x, input->Controllers[1].StickAverage.y, 0.f };
    vec3s vel = (vec3s){ game_state->velocities.data[entity].x, game_state->velocities.data[entity].y, 0.f };
    vel = glms_vec3_normalize(vel);
    // printf("vel = {%f, %f, %f}\n", vel.x, vel.y, vel.z);
    // vec2s vel = input->Controllers[1].StickAverage;
    // printf("%f, %f\n", vel.x, vel.y);
    vec3s b = (vec3s){ 0.f, 1.f, 0.f }; // reference vector to extract angle
    if (glms_vec3_norm(vel)) {
        game_state->rotations.data[entity].z = glms_vec3_angle(vel, b);
        if (vel.x > 0.f) {
            b = glms_vec3_scale(b, -1.f);
            game_state->rotations.data[entity].z = glms_vec3_angle(vel, b);
            game_state->rotations.data[entity].z += Pi;
        }
    }
    // printf("rot.z = %f\n", glm_deg(game_state->rotations.data[entity].z));
    // printf("norm = %f\n", glms_vec3_norm(vel));
    // printf("dot = %f\n", glms_vec3_dot(vel, b));
}

//---------------------------------------------------------------------------------------------------
// entity
//---------------------------------------------------------------------------------------------------
i32 EntityHero;

i32 EntityEnemy;
// i32 EntityEnemy[EntityMaxCount];

i32 EntityBox0;
i32 EntityBox1;
i32 EntityBox2;
i32 EntityBox3;
i32 EntityBox4;
i32 EntityBox5;
i32 EntityBox6;
i32 EntityBox7;
i32 EntityBox8;

void proc(i32 entity, DynamicArchetype *dynamic_archetype, vec3s pos) {
        // entity = entityDataAdd(&dynamic_archetype->entity_data);
        dynamic_archetype->game_state.positions.data[entity] = pos;
        dynamic_archetype->game_state.scales.data[entity] = (vec3s){1.f, 1.f, 1.f};
        dynamic_archetype->game_state.speeds.data[entity] = 5.f;
        dynamic_archetype->game_state.shapes.data[entity] = circle_shape;
        dynamic_archetype->dbg_state.vaos.data[entity] = MeshDataArray[circle_mesh].vao;
        dynamic_archetype->dbg_state.idxcounts.data[entity] = MeshDataArray[circle_mesh].indices_count;
        dynamic_archetype->dbg_state.shaderPrograms.data[entity] = ShaderDataArray[dbg_shader];
        dynamic_archetype->dbg_state.textures.data[entity] = TexDataArray[white_tex];
        dynamic_archetype->gfx_state.vaos.data[entity] = MeshDataArray[crag_mesh].vao;
        dynamic_archetype->gfx_state.idxcounts.data[entity] = MeshDataArray[crag_mesh].indices_count;
        dynamic_archetype->gfx_state.shaderPrograms.data[entity] = ShaderDataArray[simple_shader];
        dynamic_archetype->gfx_state.textures.data[entity] = TexDataArray[CragColor2_tex];
        dynamic_archetype->attrib_state.health.data[entity] = 100.f;
        dynamic_archetype->attrib_state.damage.data[entity] = 10.f;
        dynamic_archetype->attrib_state.alive.data[entity] = true;
}

// is a facing b?
i8 isFacing(GameState *game_state, i32 entity_a, i32 entity_b) {
    // attack
    vec3s pos_hero = game_state->positions.data[entity_a];
    // printf("pos_hero = {%f, %f, %f}\n", pos_hero.x, pos_hero.y, pos_hero.z);
    vec3s pos_enemy = game_state->positions.data[entity_b];
    vec3s enemy2hero = glms_vec3_sub(pos_hero, pos_enemy);
    vec3s hero2enemy = glms_vec3_sub(pos_enemy, pos_hero);
    f32 dist = glms_vec3_norm(enemy2hero);
    // printf("distance hero enemy = %f\n", dist);
    vec3s herofacing = (vec3s){0.f, 1.f, 0.f};
    herofacing = glms_vec3_rotate(herofacing, game_state->rotations.data[entity_a].z, (vec3s){0.f, 0.f, 1.f});
    // printf("herofacing = {%f, %f, %f}\n", herofacing.x, herofacing.y, herofacing.z);
    f32 dot = glms_dot(glms_vec3_normalize(herofacing), glms_vec3_normalize(hero2enemy));
    // printf("dot = %f\n", dot);
    return dist < 3.f && dot > .75f ? 1 : 0;
    // printf("can_attack = %d\n", can_attack);
    // printf("enemy health = %f\n", game_state->health.data[entity_b]);
}

//---------------------------------------------------------------------------------------------------
// game
//---------------------------------------------------------------------------------------------------
// GameState *game_state = NULL;
// GfxState *gfx_state = NULL;
StaticArchetype *static_archetype = NULL;
DynamicArchetype *dynamic_archetype = NULL;

i8 attack_buffer[MaxEntityAllocCount];

f32 attack_at = 1.f;
f32 attack_time = 0.f;
i8 attacking = 0;

mat4s view;
mat4s proj;

void gameUpdateAndRender(GameMemory *memory, GameClocks game_clocks, GameInput *input) {
    // printf("DeltaTime: %f\n", game_clocks.DeltaTime);
    // memory is zero
    // init
    if (!memory->Initialized) {
        memory->Initialized = true;

        // i32 m[] = {circle_mesh, box_mesh, wall_mesh, pig_mesh, crag_mesh};
        MeshDataArray[circle_mesh] = MeshDataInitialize(circle);
        MeshDataArray[box_mesh] = MeshDataInitialize(box);
        MeshDataArray[wall_mesh] = MeshDataInitialize(wall);
        MeshDataArray[pig_mesh] = MeshDataInitialize(pig);
        MeshDataArray[crag_mesh] = MeshDataInitialize(crag);
        MeshDataArray[column_mesh] = MeshDataInitialize(column);
        // MeshVAOGen(&MeshDataArray->MeshVAOArray[crag_mesh], &MeshDataArray[crag_mesh]);
        // for (i32 meshiter = 0; meshiter < nmeshes; ++meshiter) {
        //     MeshDataArray[wall_mesh] = MeshDataInitialize(wall_vertices, sizeofarray(wall_vertices), wall_indices, sizeofarray(wall_indices));
        //     MeshVAOGen(&MeshVAOArray[wall_mesh], &MeshDataArray[wall_mesh]);
        // }

        textureCreate(&TexDataArray[CragColor2_tex], "resources/CragColor2.jpg");
        textureCreate(&TexDataArray[stone_tex], "resources/stone.jpg");
        textureCreate(&TexDataArray[white_tex], "resources/white.jpg");

        shaderCreate(&ShaderDataArray[simple_shader], "resources/simple.vert", "resources/simple.frag");
        shaderCreate(&ShaderDataArray[dbg_shader], "resources/dbg.vert", "resources/dbg.frag");
        // Arena allocations?
        // GameState *game_state = memory->PermanentStorage;
        // GfxState *gfx_state = memory->PermanentStorage;
        // game_state = malloc(sizeof(GameState));
        // gfx_state = malloc(sizeof(GfxState));
 
        // alloc
        // gameStateAlloc(game_state);
        // gfxStateAlloc(gfx_state);
        static_archetype = staticArchetypeAlloc(MaxEntityAllocCount);
        dynamic_archetype = dynamicArchetypeAlloc(MaxEntityAllocCount);

        // hero
        EntityHero = entityDataAdd(&dynamic_archetype->entity_data);
        dynamic_archetype->game_state.positions.data[EntityHero] = (vec3s){0.f, 0.f, 0.f};
        dynamic_archetype->game_state.scales.data[EntityHero] = (vec3s){1.f, 1.f, 1.f};
        dynamic_archetype->game_state.speeds.data[EntityHero] = 8.f;
        dynamic_archetype->game_state.shapes.data[EntityHero] = circle_shape;
        dynamic_archetype->dbg_state.vaos.data[EntityHero] = MeshDataArray[circle_mesh].vao;
        dynamic_archetype->dbg_state.idxcounts.data[EntityHero] = MeshDataArray[circle_mesh].indices_count;
        dynamic_archetype->dbg_state.shaderPrograms.data[EntityHero] = ShaderDataArray[dbg_shader];
        dynamic_archetype->dbg_state.textures.data[EntityHero] = TexDataArray[white_tex];
        dynamic_archetype->gfx_state.vaos.data[EntityHero] = MeshDataArray[crag_mesh].vao;
        dynamic_archetype->gfx_state.idxcounts.data[EntityHero] = MeshDataArray[crag_mesh].indices_count;
        dynamic_archetype->gfx_state.shaderPrograms.data[EntityHero] = ShaderDataArray[simple_shader];
        dynamic_archetype->gfx_state.textures.data[EntityHero] = TexDataArray[CragColor2_tex];
        dynamic_archetype->attrib_state.health.data[EntityHero] = 100.f;
        dynamic_archetype->attrib_state.damage.data[EntityHero] = 10.f;
        dynamic_archetype->attrib_state.alive.data[EntityHero] = true;

        EntityEnemy = entityDataAdd(&dynamic_archetype->entity_data);
        dynamic_archetype->game_state.positions.data[EntityEnemy] = (vec3s){-0.f, -4.f, 0.f};
        dynamic_archetype->game_state.scales.data[EntityEnemy] = (vec3s){1.f, 1.f, 1.f};
        dynamic_archetype->game_state.speeds.data[EntityEnemy] = 5.f;
        dynamic_archetype->game_state.shapes.data[EntityEnemy] = circle_shape;
        dynamic_archetype->dbg_state.vaos.data[EntityEnemy] = MeshDataArray[circle_mesh].vao;
        dynamic_archetype->dbg_state.idxcounts.data[EntityEnemy] = MeshDataArray[circle_mesh].indices_count;
        dynamic_archetype->dbg_state.shaderPrograms.data[EntityEnemy] = ShaderDataArray[dbg_shader];
        dynamic_archetype->dbg_state.textures.data[EntityEnemy] = TexDataArray[white_tex];
        dynamic_archetype->gfx_state.vaos.data[EntityEnemy] = MeshDataArray[crag_mesh].vao;
        dynamic_archetype->gfx_state.idxcounts.data[EntityEnemy] = MeshDataArray[crag_mesh].indices_count;
        dynamic_archetype->gfx_state.shaderPrograms.data[EntityEnemy] = ShaderDataArray[simple_shader];
        dynamic_archetype->gfx_state.textures.data[EntityEnemy] = TexDataArray[CragColor2_tex];
        dynamic_archetype->attrib_state.health.data[EntityEnemy] = 100.f;
        dynamic_archetype->attrib_state.damage.data[EntityEnemy] = 10.f;
        dynamic_archetype->attrib_state.alive.data[EntityEnemy] = true;

//         for (i32 i = 0; i < EntityMaxCount; ++i) {
//             EntityEnemy[i] = entityDataAdd(&dynamic_archetype->entity_data);
//             proc(EntityEnemy[i], dynamic_archetype, (vec3s){-0.f, (f32)i * -4.f, 0.f});
//         }

        EntityBox0 = entityDataAdd(&static_archetype->entity_data);
        static_archetype->game_state.positions.data[EntityBox0] = (vec3s){0.f, 4.f, 0.f};
        static_archetype->game_state.scales.data[EntityBox0] = (vec3s){1.f, 1.f, 1.f};
        static_archetype->game_state.speeds.data[EntityBox0] = .0f;
        static_archetype->game_state.shapes.data[EntityBox0] = box_shape;
        static_archetype->dbg_state.vaos.data[EntityBox0] = MeshDataArray[box_mesh].vao;
        static_archetype->dbg_state.idxcounts.data[EntityBox0] = MeshDataArray[box_mesh].indices_count;
        static_archetype->dbg_state.shaderPrograms.data[EntityBox0] = ShaderDataArray[dbg_shader];
        static_archetype->dbg_state.textures.data[EntityBox0] = TexDataArray[white_tex];
        static_archetype->gfx_state.vaos.data[EntityBox0] = MeshDataArray[wall_mesh].vao;
        static_archetype->gfx_state.idxcounts.data[EntityBox0] = MeshDataArray[wall_mesh].indices_count;
        static_archetype->gfx_state.shaderPrograms.data[EntityBox0] = ShaderDataArray[simple_shader];
        static_archetype->gfx_state.textures.data[EntityBox0] = TexDataArray[stone_tex];

        EntityBox1 = entityDataAdd(&static_archetype->entity_data);
        static_archetype->game_state.positions.data[EntityBox1] = (vec3s){4.f, 4.f, 0.f};
        static_archetype->game_state.scales.data[EntityBox1] = (vec3s){1.f, 1.f, 1.f};
        static_archetype->game_state.speeds.data[EntityBox1] = .0f;
        static_archetype->game_state.shapes.data[EntityBox1] = box_shape;
        static_archetype->dbg_state.vaos.data[EntityBox1] = MeshDataArray[box_mesh].vao;
        static_archetype->dbg_state.idxcounts.data[EntityBox1] = MeshDataArray[box_mesh].indices_count;
        static_archetype->dbg_state.shaderPrograms.data[EntityBox1] = ShaderDataArray[dbg_shader];
        static_archetype->dbg_state.textures.data[EntityBox1] = TexDataArray[white_tex];
        static_archetype->gfx_state.vaos.data[EntityBox1] = MeshDataArray[wall_mesh].vao;
        static_archetype->gfx_state.idxcounts.data[EntityBox1] = MeshDataArray[wall_mesh].indices_count;
        static_archetype->gfx_state.shaderPrograms.data[EntityBox1] = ShaderDataArray[simple_shader];
        static_archetype->gfx_state.textures.data[EntityBox1] = TexDataArray[stone_tex];

        EntityBox2 = entityDataAdd(&static_archetype->entity_data);
        static_archetype->game_state.positions.data[EntityBox2] = (vec3s){2.f, 4.f, 0.f};
        static_archetype->game_state.scales.data[EntityBox2] = (vec3s){1.f, 1.f, 1.f};
        static_archetype->game_state.speeds.data[EntityBox2] = .0f;
        static_archetype->game_state.shapes.data[EntityBox2] = box_shape;
        static_archetype->dbg_state.vaos.data[EntityBox2] = MeshDataArray[box_mesh].vao;
        static_archetype->dbg_state.idxcounts.data[EntityBox2] = MeshDataArray[box_mesh].indices_count;
        static_archetype->dbg_state.shaderPrograms.data[EntityBox2] = ShaderDataArray[dbg_shader];
        static_archetype->dbg_state.textures.data[EntityBox2] = TexDataArray[white_tex];
        static_archetype->gfx_state.vaos.data[EntityBox2] = MeshDataArray[wall_mesh].vao;
        static_archetype->gfx_state.idxcounts.data[EntityBox2] = MeshDataArray[wall_mesh].indices_count;
        static_archetype->gfx_state.shaderPrograms.data[EntityBox2] = ShaderDataArray[simple_shader];
        static_archetype->gfx_state.textures.data[EntityBox2] = TexDataArray[stone_tex];

        EntityBox3 = entityDataAdd(&static_archetype->entity_data);
        static_archetype->game_state.positions.data[EntityBox3] = (vec3s){-2.f, 4.f, 0.f};
        static_archetype->game_state.scales.data[EntityBox3] = (vec3s){1.f, 1.f, 1.f};
        static_archetype->game_state.speeds.data[EntityBox3] = .0f;
        static_archetype->game_state.shapes.data[EntityBox3] = box_shape;
        static_archetype->dbg_state.vaos.data[EntityBox3] = MeshDataArray[box_mesh].vao;
        static_archetype->dbg_state.idxcounts.data[EntityBox3] = MeshDataArray[box_mesh].indices_count;
        static_archetype->dbg_state.shaderPrograms.data[EntityBox3] = ShaderDataArray[dbg_shader];
        static_archetype->dbg_state.textures.data[EntityBox3] = TexDataArray[white_tex];
        static_archetype->gfx_state.vaos.data[EntityBox3] = MeshDataArray[wall_mesh].vao;
        static_archetype->gfx_state.idxcounts.data[EntityBox3] = MeshDataArray[wall_mesh].indices_count;
        static_archetype->gfx_state.shaderPrograms.data[EntityBox3] = ShaderDataArray[simple_shader];
        static_archetype->gfx_state.textures.data[EntityBox3] = TexDataArray[stone_tex];

        EntityBox4 = entityDataAdd(&static_archetype->entity_data);
        static_archetype->game_state.positions.data[EntityBox4] = (vec3s){-4.f, 4.f, 0.f};
        static_archetype->game_state.scales.data[EntityBox4] = (vec3s){1.f, 1.f, 1.f};
        static_archetype->game_state.speeds.data[EntityBox4] = .0f;
        static_archetype->game_state.shapes.data[EntityBox4] = box_shape;
        static_archetype->dbg_state.vaos.data[EntityBox4] = MeshDataArray[box_mesh].vao;
        static_archetype->dbg_state.idxcounts.data[EntityBox4] = MeshDataArray[box_mesh].indices_count;
        static_archetype->dbg_state.shaderPrograms.data[EntityBox4] = ShaderDataArray[dbg_shader];
        static_archetype->dbg_state.textures.data[EntityBox4] = TexDataArray[white_tex];
        static_archetype->gfx_state.vaos.data[EntityBox4] = MeshDataArray[wall_mesh].vao;
        static_archetype->gfx_state.idxcounts.data[EntityBox4] = MeshDataArray[wall_mesh].indices_count;
        static_archetype->gfx_state.shaderPrograms.data[EntityBox4] = ShaderDataArray[simple_shader];
        static_archetype->gfx_state.textures.data[EntityBox4] = TexDataArray[stone_tex];

        EntityBox5 = entityDataAdd(&static_archetype->entity_data);
        static_archetype->game_state.positions.data[EntityBox5] = (vec3s){-4.f, 0.f, 0.f};
        static_archetype->game_state.scales.data[EntityBox5] = (vec3s){1.f, 1.f, 1.f};
        static_archetype->game_state.speeds.data[EntityBox5] = .0f;
        static_archetype->game_state.shapes.data[EntityBox5] = circle_shape;
        static_archetype->dbg_state.vaos.data[EntityBox5] = MeshDataArray[circle_mesh].vao;
        static_archetype->dbg_state.idxcounts.data[EntityBox5] = MeshDataArray[circle_mesh].indices_count;
        static_archetype->dbg_state.shaderPrograms.data[EntityBox5] = ShaderDataArray[dbg_shader];
        static_archetype->dbg_state.textures.data[EntityBox5] = TexDataArray[white_tex];
        static_archetype->gfx_state.vaos.data[EntityBox5] = MeshDataArray[column_mesh].vao;
        static_archetype->gfx_state.idxcounts.data[EntityBox5] = MeshDataArray[column_mesh].indices_count;
        static_archetype->gfx_state.shaderPrograms.data[EntityBox5] = ShaderDataArray[simple_shader];
        static_archetype->gfx_state.textures.data[EntityBox5] = TexDataArray[stone_tex];

        EntityBox6 = entityDataAdd(&static_archetype->entity_data);
        static_archetype->game_state.positions.data[EntityBox6] = (vec3s){4.f, 0.f, 0.f};
        static_archetype->game_state.scales.data[EntityBox6] = (vec3s){1.f, 1.f, 1.f};
        static_archetype->game_state.speeds.data[EntityBox6] = .0f;
        static_archetype->game_state.shapes.data[EntityBox6] = circle_shape;
        static_archetype->dbg_state.vaos.data[EntityBox6] = MeshDataArray[circle_mesh].vao;
        static_archetype->dbg_state.idxcounts.data[EntityBox6] = MeshDataArray[circle_mesh].indices_count;
        static_archetype->dbg_state.shaderPrograms.data[EntityBox6] = ShaderDataArray[dbg_shader];
        static_archetype->dbg_state.textures.data[EntityBox6] = TexDataArray[white_tex];
        static_archetype->gfx_state.vaos.data[EntityBox6] = MeshDataArray[column_mesh].vao;
        static_archetype->gfx_state.idxcounts.data[EntityBox6] = MeshDataArray[column_mesh].indices_count;
        static_archetype->gfx_state.shaderPrograms.data[EntityBox6] = ShaderDataArray[simple_shader];
        static_archetype->gfx_state.textures.data[EntityBox6] = TexDataArray[stone_tex];

        for (int i = 0; i < dynamic_archetype->entity_data.MaxEntityCount; ++i) {
            // dynamic_archetype->game_state.models.data[i] = glms_mat4_identity();
            dynamic_archetype->gfx_state.models.data[i] = glms_mat4_identity();
        }
        for (int i = 0; i < static_archetype->entity_data.MaxEntityCount; ++i) {
            // static_archetype->game_state.models.data[i] = glms_mat4_identity();
            static_archetype->gfx_state.models.data[i] = glms_mat4_identity();
        }

        // MVP
        view = glms_mat4_identity();
        // view = glms_translate(view, (vec3s){0.f, 0.f, -15.f});
        // // game_state->view = glms_rotate(game_state->view, glm_rad(-45.f), (vec3s){1.f, 0.f, 0.f});
        // // game_state->view = glms_rotate(game_state->view, glm_rad(-45.f), (vec3s){0.f, 0.f, 1.f});
        // view = glms_scale(view, (vec3s){1.f, 1.f, 1.f});

        proj = glms_mat4_identity();
        proj = glms_perspective(glm_rad(20.f), 800.f / 600.f, 0.1f, 100.f);
        // game_state->model = glms_rotate(game_state->model, glm_rad(90.f), (vec3s){0.f, 0.f, 1.f});
        // game_state->model = glms_scale(game_state->model, (vec3s){.5f, .5f, .5f});
        printf("dy.MaxEntityCount = %d\n", dynamic_archetype->entity_data.MaxEntityCount);
        printf("st.MaxEntityCount = %d\n", static_archetype->entity_data.MaxEntityCount);
        printf("njin::states initialization::complete\n");
        puts("");
    }

    //--------------------------------------------------------------------------------------------------- 
    //input
    //--------------------------------------------------------------------------------------------------- 
    // GameControllerInput *input0 = &input->Controllers[0];
    for (i32 controller_index = 0; controller_index < sizeofarray(input->Controllers); ++controller_index) {
        vec3s rotated_input = (vec3s){input->Controllers[controller_index].StickAverage.x, input->Controllers[controller_index].StickAverage.y, 0.f};
        rotated_input = glms_vec3_rotate( rotated_input, glm_rad(45.f), (vec3s){0.f, 0.f, 1.f});
        const f32 speed = dynamic_archetype->game_state.speeds.data[EntityHero];
        if (input->Controllers[controller_index].IsAnalogue) {
            // dynamic_archetype->game_state.velocities.data[EntityHero].x = input->Controllers[controller_index].StickAverage.x * speed;
            // dynamic_archetype->game_state.velocities.data[EntityHero].y = input->Controllers[controller_index].StickAverage.y * speed;
            dynamic_archetype->game_state.velocities.data[EntityHero].x = rotated_input.x * speed * game_clocks.DeltaTime;
            dynamic_archetype->game_state.velocities.data[EntityHero].y = rotated_input.y * speed * game_clocks.DeltaTime;
            if (input->Controllers[controller_index].RightShoulder.EndedDown) {
                attack_buffer[EntityHero] = true;
            } else {
                attack_buffer[EntityHero] = false;
            }
            if (input->Controllers[controller_index].RightTrigger) {
            }
            if (input->Controllers[controller_index].LeftTrigger) {
            }
        }
        // run only on index zero (which is keyboard)
        // BUG idk why this doesnt work the same way on 
        // different machines... investigate this!
        // dynamic_archetype->game_state.velocities.data[EntityHero].x = 0.f;
        // dynamic_archetype->game_state.velocities.data[EntityHero].y = 0.f;

        if (input->Controllers[0].Left.EndedDown) {
            dynamic_archetype->game_state.velocities.data[EntityHero].x = -speed;
        }
        if (input->Controllers[0].Right.EndedDown) {
            dynamic_archetype->game_state.velocities.data[EntityHero].x = speed;
        }
        if (input->Controllers[0].Up.EndedDown) {
            dynamic_archetype->game_state.velocities.data[EntityHero].y = speed;
        }
        if (input->Controllers[0].Down.EndedDown) {
            dynamic_archetype->game_state.velocities.data[EntityHero].y = -speed;
        }
// #define KB
#ifdef KB
        if (input->Controllers[0].RightShoulder.EndedDown) {
            attack_buffer[EntityHero] = true;
        } else {
            attack_buffer[EntityHero] = false;
        }
#endif
    }

    //--------------------------------------------------------------------------------------------------- 
    // update
    //--------------------------------------------------------------------------------------------------- 
    // ai
    // result = amplitude * sin(period * (x + phase)) + vertical
    f32 period = (2.f * Pi) / 3;
    f32 result = sin(game_clocks.TimeElapsed * 0.001 * period) * dynamic_archetype->game_state.speeds.data[EntityEnemy] * game_clocks.DeltaTime;
    // dynamic_archetype->game_state.velocities.data[EntityEnemy].x = result;
    // printf("result = %f\n", result);
    // printf("timeel= %llu\n", game_clocks.TimeElapsed);
    // printf("EntityHero vel = {%f, %f, %f}\n", dynamic_archetype->game_state.velocities.data[EntityHero].x, game_state->velocities.data[EntityHero].y, game_state->velocities.data[EntityHero].z);
    // rot += 0.1f;
    static f32 val;
    val += 1.0f;
    // dynamic_archetype->game_state.rotations.data[EntityEnemy].x = glm_rad(val);
    // dynamic_archetype->game_state.rotations.data[EntityEnemy].y = glm_rad(val);
    // dynamic_archetype->game_state.rotations.data[EntityEnemy].z = glm_rad(val);

    // attributes
    // printf("\033[s");
    // printf("attack_time = %f", attack_time); printfnln();
    log("attack_time = %f", attack_time);
    log("attack_buffer[EntityHero] = %d", attack_buffer[EntityHero]);
    // printf("\r");
    // printf("\b");
    // printf("\b");
    // printf("\b");
    // printf("\b");
    for (int i = 0; i < dynamic_archetype->entity_data.MaxEntityCount; ++i) {
        for (int j = 0; j < dynamic_archetype->entity_data.MaxEntityCount; ++j) {
            if (i != j) {
                if (attack_buffer[i] == true) {
                    attack_time += game_clocks.DeltaTime;
                    if (attack_time >= attack_at) {
                        attack_time = 0.f;
                        if (isFacing(&dynamic_archetype->game_state, i, j)) {
                            dynamic_archetype->attrib_state.health.data[j] -= dynamic_archetype->attrib_state.damage.data[i];
                            glm_clamp(dynamic_archetype->attrib_state.health.data[j], 0.f, 100.f);
                        }
                    }
                }
            }
        }
    }
    // for (i32 i = 0; i < EntityMaxCount; ++i) {
    //     if (attack_buffer[i] == false) {
    //         attack_time = attack_at;
    //     }
    // }
    if (attack_buffer[EntityHero] == false) {
        attack_time = attack_at * .5f;
    }
    // death
    log("health[EntityEnemy] = %f", dynamic_archetype->attrib_state.health.data[EntityEnemy]);
    for (int i = 0; i < dynamic_archetype->entity_data.MaxEntityCount; ++i) {
        // printf("health[%d] = %f\n", i, dynamic_archetype->attrib_state.health.data[i]);
        if (dynamic_archetype->attrib_state.health.data[i] == 0.f) {
            dynamic_archetype->game_state.positions.data[i] = (vec3s){1000.f, 1000.f, 1000.f};
        }
    }
    // integration
    for (int i = 0; i < dynamic_archetype->entity_data.MaxEntityCount; ++i) {
        dynamic_archetype->game_state.velocities.data[i] = glms_vec3_normalize(dynamic_archetype->game_state.velocities.data[i]);
        // printf("delta = %f\n", game_clocks.DeltaTime);
        // printf("speed = %f\n", dynamic_archetype->game_state.speeds.data[i]);
        // printf("speed x delta = %f\n", dynamic_archetype->game_state.speeds.data[i] * game_clocks.DeltaTime);
        dynamic_archetype->game_state.velocities.data[i] = glms_vec3_scale(dynamic_archetype->game_state.velocities.data[i], dynamic_archetype->game_state.speeds.data[i] * game_clocks.DeltaTime);
        dynamic_archetype->game_state.positions.data[i] = glms_vec3_add(dynamic_archetype->game_state.positions.data[i], dynamic_archetype->game_state.velocities.data[i]);
        gameStateSetAngleToVelocity(&dynamic_archetype->game_state, i);
    }
    // for (int i = 0; i < static_archetype->entity_data.MaxEntityCount; ++i) {
    //     static_archetype->game_state.velocities.data[i] = glms_vec3_normalize(static_archetype->game_state.velocities.data[i]);
    //     static_archetype->game_state.velocities.data[i] = glms_vec3_scale(static_archetype->game_state.velocities.data[i], static_archetype->game_state.speeds.data[i] * game_clocks.DeltaTime);
    //     static_archetype->game_state.positions.data[i] = glms_vec3_add(static_archetype->game_state.positions.data[i], static_archetype->game_state.velocities.data[i]);
    // }

    // collisions
    const i32 max_pass_count = 3;
    for (i32 pass = 0; pass < max_pass_count; pass += 1) {
        for (i32 i = 0; i < dynamic_archetype->entity_data.MaxEntityCount; ++i) {
            for (i32 j = 0; j < static_archetype->entity_data.MaxEntityCount; ++j) {
                collide(&dynamic_archetype->game_state, i, &static_archetype->game_state, j);
            }
        }
    }
    for (i32 pass = 0; pass < max_pass_count; pass += 1) {
        for (i32 i = 0; i < dynamic_archetype->entity_data.MaxEntityCount; ++i) {
            for (i32 j = 0; j < dynamic_archetype->entity_data.MaxEntityCount; ++j) {
                collide(&dynamic_archetype->game_state, i, &dynamic_archetype->game_state, j);
            }
        }
    }

    // camera
    // idk if this is proper, also, should Z be up or Y up????
    view = glms_mat4_identity();
    const f32 zoffset = 20.f;
    const f32 xoffset = zoffset * .75f;
    const f32 yoffset = zoffset * .75f;
    view = glms_rotate(view, glm_rad(-45.f), (vec3s){1.f, 0.f, 0.f});
    view = glms_rotate(view, glm_rad(0.f), (vec3s){0.f, 1.f, 0.f});
    view = glms_rotate(view, glm_rad(-45.f), (vec3s){0.f, 0.f, 1.f});
    view = glms_translate(view, (vec3s){-dynamic_archetype->game_state.positions.data[EntityHero].x - xoffset, -dynamic_archetype->game_state.positions.data[EntityHero].y + yoffset, -zoffset});

    // mouse deprojection
    // printf("rot = %f\n", rot);
    // game_state->models.data[EntityHero] = glms_translate(game_state->models.data[EntityHero], (vec3s){((f32)input->MousePos.x / (1024.f / 4.f)) - 2.f, (((f32)input->MousePos.y / (576.f / 4.f)) * -1.f) + 2.f, 0.f});
    // game_state->models.data[EntityHero] = glms_translate(game_state->models.data[EntityHero], game_state->positions.data[EntityHero]);
    // game_state->models.data[EntityHero] = glms_rotate(game_state->models.data[EntityHero], glm_rad(rot), (vec3s){1.f, 0.f, 1.f});
    localpersist bool s = true;
    // printf("%d\n", input->MouseButtons[0].EndedDown);
    if (input->MouseButtons[0].EndedDown) { s = false; } else { s = true; }
    // glUniform1f(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "scl"), s);
    // // glUniform3f(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "inputPos"), input->MousePos.x, 0.f, 0.f);
    // // glUniform3f(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "inputPos"), 0.f, 0.f, 0.f);

    // model matrices
    for (i32 i = 0; i < dynamic_archetype->entity_data.MaxEntityCount; ++i) {
        dynamic_archetype->gfx_state.models.data[i] = glms_mat4_identity();
        dynamic_archetype->gfx_state.models.data[i] = glms_translate(dynamic_archetype->gfx_state.models.data[i], dynamic_archetype->game_state.positions.data[i]);
        dynamic_archetype->gfx_state.models.data[i] = glms_rotate_x(dynamic_archetype->gfx_state.models.data[i], dynamic_archetype->game_state.rotations.data[i].x);
        dynamic_archetype->gfx_state.models.data[i] = glms_rotate_y(dynamic_archetype->gfx_state.models.data[i], dynamic_archetype->game_state.rotations.data[i].y);
        dynamic_archetype->gfx_state.models.data[i] = glms_rotate_z(dynamic_archetype->gfx_state.models.data[i], dynamic_archetype->game_state.rotations.data[i].z);
        dynamic_archetype->gfx_state.models.data[i] = glms_scale(dynamic_archetype->gfx_state.models.data[i], dynamic_archetype->game_state.scales.data[i]);
        dynamic_archetype->dbg_state.models.data[i] = dynamic_archetype->gfx_state.models.data[i];
        // dynamic_archetype->gfx_state.models.data[i] = dynamic_archetype->game_state.models.data[i];
    }
    for (i32 i = 0; i < static_archetype->entity_data.MaxEntityCount; ++i) {
        static_archetype->gfx_state.models.data[i] = glms_mat4_identity();
        static_archetype->gfx_state.models.data[i] = glms_translate(static_archetype->gfx_state.models.data[i], static_archetype->game_state.positions.data[i]);
        // static_archetype->gfx_state.models.data[i] = glms_rotate_x(static_archetype->gfx_state.models.data[i], static_archetype->game_state.rotations.data[i].x);
        // static_archetype->gfx_state.models.data[i] = glms_rotate_y(static_archetype->gfx_state.models.data[i], static_archetype->game_state.rotations.data[i].y);
        // static_archetype->gfx_state.models.data[i] = glms_rotate_z(static_archetype->gfx_state.models.data[i], static_archetype->game_state.rotations.data[i].z);
        static_archetype->gfx_state.models.data[i] = glms_scale(static_archetype->gfx_state.models.data[i], static_archetype->game_state.scales.data[i]);
        static_archetype->dbg_state.models.data[i] = static_archetype->gfx_state.models.data[i];
        // static_archetype->gfx_state.models.data[i] = static_archetype->game_state.models.data[i];
    }

    //--------------------------------------------------------------------------------------------------- 
    // render
    //--------------------------------------------------------------------------------------------------- 
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    // glDisable(GL_DEPTH_TEST);
    for (i32 i = 0; i < dynamic_archetype->entity_data.MaxEntityCount; ++i) {
        glBindTexture(GL_TEXTURE_2D, dynamic_archetype->dbg_state.textures.data[i]);
        glUseProgram(dynamic_archetype->dbg_state.shaderPrograms.data[i]);
        glUniform4f(glGetUniformLocation(dynamic_archetype->dbg_state.shaderPrograms.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        glUniformMatrix4fv(glGetUniformLocation(dynamic_archetype->dbg_state.shaderPrograms.data[i], "model"), 1, GL_FALSE, &dynamic_archetype->dbg_state.models.data[i].m00);
        glUniformMatrix4fv(glGetUniformLocation(dynamic_archetype->dbg_state.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(glGetUniformLocation(dynamic_archetype->dbg_state.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(dynamic_archetype->dbg_state.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, dynamic_archetype->dbg_state.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < dynamic_archetype->entity_data.MaxEntityCount; ++i) {
        glBindTexture(GL_TEXTURE_2D, dynamic_archetype->gfx_state.textures.data[i]);
        glUseProgram(dynamic_archetype->gfx_state.shaderPrograms.data[i]);
        glUniform4f(glGetUniformLocation(dynamic_archetype->gfx_state.shaderPrograms.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        glUniformMatrix4fv(glGetUniformLocation(dynamic_archetype->gfx_state.shaderPrograms.data[i], "model"), 1, GL_FALSE, &dynamic_archetype->gfx_state.models.data[i].m00);
        glUniformMatrix4fv(glGetUniformLocation(dynamic_archetype->gfx_state.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(glGetUniformLocation(dynamic_archetype->gfx_state.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(dynamic_archetype->gfx_state.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, dynamic_archetype->gfx_state.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }

    for (i32 i = 0; i < static_archetype->entity_data.MaxEntityCount; ++i) {
        glBindTexture(GL_TEXTURE_2D, static_archetype->dbg_state.textures.data[i]);
        glUseProgram(static_archetype->dbg_state.shaderPrograms.data[i]);
        glUniform4f(glGetUniformLocation(static_archetype->dbg_state.shaderPrograms.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        glUniformMatrix4fv(glGetUniformLocation(static_archetype->dbg_state.shaderPrograms.data[i], "model"), 1, GL_FALSE, &static_archetype->dbg_state.models.data[i].m00);
        glUniformMatrix4fv(glGetUniformLocation(static_archetype->dbg_state.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(glGetUniformLocation(static_archetype->dbg_state.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(static_archetype->dbg_state.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, static_archetype->dbg_state.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }
    for (i32 i = 0; i < static_archetype->entity_data.MaxEntityCount; ++i) {
        glBindTexture(GL_TEXTURE_2D, static_archetype->gfx_state.textures.data[i]);
        glUseProgram(static_archetype->gfx_state.shaderPrograms.data[i]);
        glUniform4f(glGetUniformLocation(static_archetype->gfx_state.shaderPrograms.data[i], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
        glUniformMatrix4fv(glGetUniformLocation(static_archetype->gfx_state.shaderPrograms.data[i], "model"), 1, GL_FALSE, &static_archetype->gfx_state.models.data[i].m00);
        glUniformMatrix4fv(glGetUniformLocation(static_archetype->gfx_state.shaderPrograms.data[i], "view"), 1, GL_FALSE, &view.m00);
        glUniformMatrix4fv(glGetUniformLocation(static_archetype->gfx_state.shaderPrograms.data[i], "proj"), 1, GL_FALSE, &proj.m00);
        glBindVertexArray(static_archetype->gfx_state.vaos.data[i]);
        glDrawElements(GL_TRIANGLES, static_archetype->gfx_state.idxcounts.data[i], GL_UNSIGNED_INT, 0);
    }

    clear();
    return;
}
