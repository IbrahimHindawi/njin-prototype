#pragma once

#include "stb_image.h"

#include <core.h>
#include <stddef.h>

#include <glad/glad.h>
#include <cglm/struct.h>

#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <bstrlib.h>

#include "sops.c"
#include "shops.c"

#define epsilon 1e-9
bool f32_ep_eq(f32 x, f32 y) { return fabs(x - y) < epsilon; }

// structdef(vec2) { f32 x; f32 y; };
// structdef(vec3) { f32 x; f32 y; f32 z; };
structdef(vec2i32) { i32 x; i32 y; };
structdef(vec3i32) { i32 x; i32 y; i32 z; };

// f32 vertices[] = {
//     -.5f, -.5f, .0f, 
//      .5f, -.5f, .0f,
//      .0f,  .5f, .0f
// };

f32 vertices[] = {
    // positions          // colors           // texture coords
     0.5f,  0.5f, 0.0f,   1.0f, 0.0f, 0.0f,   1.0f, 1.0f,   // top right
     0.5f, -0.5f, 0.0f,   0.0f, 1.0f, 0.0f,   1.0f, 0.0f,   // bottom right
    -0.5f, -0.5f, 0.0f,   0.0f, 0.0f, 1.0f,   0.0f, 0.0f,   // bottom left
    -0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 0.0f,   0.0f, 1.0f    // top left 
};

u32 indices[] = {  
        0, 1, 3, // first triangle
        1, 2, 3  // second triangle
};

structdef(GameMemory) {
    u64 PermanentStorageSize;
    void *PermanentStorage;
    u64 TransientStorageSize;
    void *TransientStorage;
    bool Initialized;
};

// -------------------------------------------------------------------------
// entities
// -------------------------------------------------------------------------
#define MaxEntityAllocCount 1024
#define EntityMaxCount 1000
structdef(EntityData) {
    i32 MaxEntityCount;
};

i32 entityDataAdd(EntityData *entity_data) {
    i32 old = entity_data->MaxEntityCount;
    entity_data->MaxEntityCount += 1;
    return old;
}

// -------------------------------------------------------------------------
// components
// -------------------------------------------------------------------------
structdef(AttribState) {
    hkArray_f32 health;
    hkArray_f32 damage;
    hkArray_i8 alive;
};

AttribState attribStateAlloc(usize AllocCount) {
    return (AttribState) {
        .health = hkArray_f32_create(AllocCount),
        .damage = hkArray_f32_create(AllocCount),
        .alive = hkArray_i8_create(AllocCount),
    };
}

structdef(GfxState) {
    hkArray_mat4s models;
    hkArray_vec3s positions;
    hkArray_vec3s rotations;
    hkArray_vec3s scales;
    // hkArray_vec3s colors;
    hkArray_u32 vaos;
    hkArray_u32 idxcounts;
    hkArray_u32 shaderPrograms;
    hkArray_u32 textures;
};

GfxState gfxStateAlloc(usize AllocCount) {
    GfxState gfxstate = {
        .models = hkArray_mat4s_create(AllocCount),
        .positions = hkArray_vec3s_create(AllocCount),
        .rotations = hkArray_vec3s_create(AllocCount),
        .scales = hkArray_vec3s_create(AllocCount),
        .vaos = hkArray_u32_create(AllocCount),
        .idxcounts = hkArray_u32_create(AllocCount),
        .shaderPrograms = hkArray_u32_create(AllocCount),
        .textures = hkArray_u32_create(AllocCount),
    };
    return gfxstate;
}

i32 gfxStateInit(EntityData *entity_data, GfxState *gfx_state, vec3s pos, vec3s rot, vec3s scale, i32 mesh, i32 shader, i32 tex) {
    i32 entityid = entityDataAdd(entity_data);
    gfx_state->vaos.data[entityid] = MeshDataArray[mesh].vao;
    gfx_state->idxcounts.data[entityid] = MeshDataArray[mesh].indices_count;
    gfx_state->shaderPrograms.data[entityid] = ShaderDataArray[shader];
    gfx_state->textures.data[entityid] = TexDataArray[tex];
    gfx_state->positions.data[entityid] = pos; 
    gfx_state->rotations.data[entityid] = rot; 
    gfx_state->scales.data[entityid] = scale; 
    return entityid;
}

structdef(GameState) {
    hkArray_vec3s positions;
    hkArray_vec3s velocities;
    hkArray_vec3s rotations;
    hkArray_vec3s scales;
    hkArray_f32 speeds;
    hkArray_u32 shapes;
};

GameState gameStateAlloc(usize AllocCount) {
    GameState gamestate = {
        .positions = hkArray_vec3s_create(AllocCount), 
        .velocities = hkArray_vec3s_create(AllocCount), 
        .rotations = hkArray_vec3s_create(AllocCount),
        .scales = hkArray_vec3s_create(AllocCount),
        .speeds = hkArray_f32_create(AllocCount),
        .shapes = hkArray_u32_create(AllocCount),
    };
    return gamestate;
}

// structdef(InputState) {
//     hkArray_bool attack;
//     hkArray_vec3s movement;
// };

enumdef(State) {
    idle,
    run,
    attack,
    statecount,
};

structdef(ActionState) {
    hkArray_bool actionactuated;
    hkArray_bool actionstimulus;
    hkArray_bool actioninflight;

    hkArray_f32 actiontime;
    hkArray_f32 actionreset;

    hkArray_f32 animationtime;
    hkArray_f32 animationreset;

    hkArray_bool canmove;

    hkArray_State animstateinitialized;
    hkArray_State animstates;
    hkArray_Animator animators;
};

ActionState actionStateAlloc(usize alloccount) {
    ActionState actionstate = {
        .actionactuated = hkArray_bool_create(alloccount),
        .actionstimulus = hkArray_bool_create(alloccount),
        .actioninflight = hkArray_bool_create(alloccount),

        .actiontime = hkArray_f32_create(alloccount),
        .actionreset = hkArray_f32_create(alloccount),

        .animationtime = hkArray_f32_create(alloccount),
        .animationreset = hkArray_f32_create(alloccount),

        .canmove = hkArray_bool_create(alloccount),

        .animstateinitialized = hkArray_State_create(alloccount),
        .animstates = hkArray_State_create(alloccount),
        .animators = hkArray_Animator_create(alloccount),
    };
    return actionstate;
}

structdef(DebugState) {
    hkArray_mat4s models;
    hkArray_u32 vaos;
    hkArray_u32 idxcounts;
    hkArray_u32 shaderPrograms;
    hkArray_u32 textures;
};

DebugState debugStateAlloc(usize AllocCount) {
    DebugState debugstate = {
        .models = hkArray_mat4s_create(AllocCount),
        .vaos = hkArray_u32_create(AllocCount),
        .idxcounts = hkArray_u32_create(AllocCount),
        .shaderPrograms = hkArray_u32_create(AllocCount),
        .textures = hkArray_u32_create(AllocCount),
    };
    return debugstate;
}

// -------------------------------------------------------------------------
// archetypes
// -------------------------------------------------------------------------
structdef(GroundArchetype) {
    EntityData entity_data;
    GfxState gfx_state;
};

GroundArchetype *groundArchetypeAlloc(usize AllocCount) {
    GroundArchetype *ground_archetype = malloc(sizeof(GroundArchetype));
    ground_archetype->entity_data.MaxEntityCount = 0;
    ground_archetype->gfx_state = gfxStateAlloc(AllocCount);
    return ground_archetype;
}

structdef(LightArchetype) {
    EntityData entity_data;
    GfxState gfx_state;
};

LightArchetype *lightArchetypeAlloc(usize AllocCount) {
    LightArchetype *light_archetype = malloc(sizeof(LightArchetype));
    light_archetype->entity_data.MaxEntityCount = 0;
    light_archetype->gfx_state = gfxStateAlloc(AllocCount);
    return light_archetype;
}


structdef(StaticArchetype) {
    EntityData entity_data;
    GameState game_state;
    GfxState gfx_state;
    DebugState dbg_state;
};

StaticArchetype *staticArchetypeAlloc(usize AllocCount) {
    StaticArchetype *static_archetype = malloc(sizeof(StaticArchetype));
    static_archetype->entity_data.MaxEntityCount = 0;
    static_archetype->game_state = gameStateAlloc(AllocCount);
    static_archetype->gfx_state = gfxStateAlloc(AllocCount);
    static_archetype->dbg_state = debugStateAlloc(AllocCount);
    return static_archetype;
}

structdef(DynamicArchetype) {
    EntityData entity_data;
    GameState game_state;
    GfxState gfx_state;
    AttribState attrib_state;
    DebugState dbg_state;
    ActionState actionstate;
    // AiState *ai_state;
};

DynamicArchetype *dynamicArchetypeAlloc(usize AllocCount) {
    DynamicArchetype *dynamic_archetype = malloc(sizeof(DynamicArchetype));
    dynamic_archetype->entity_data.MaxEntityCount = 0;
    dynamic_archetype->game_state = gameStateAlloc(AllocCount);
    dynamic_archetype->gfx_state = gfxStateAlloc(AllocCount);
    dynamic_archetype->attrib_state = attribStateAlloc(AllocCount);
    dynamic_archetype->dbg_state = debugStateAlloc(AllocCount);
    dynamic_archetype->actionstate = actionStateAlloc(AllocCount);
    return dynamic_archetype;
}

structdef(GameClocks) {
    u64 TimeElapsed;
    f32 DeltaTime;
};

structdef(GameButtonState) {
    int HalfTransitionCount;
    bool EndedDown;
};

structdef(GameControllerInput) {
    bool IsAnalogue;
    bool IsConnected;
    vec3s StickAverage;
    i8 LeftTrigger;
    i8 RightTrigger;
    union {
        GameButtonState Buttons[14];
        struct {
            GameButtonState Up;
            GameButtonState Down;
            GameButtonState Left;
            GameButtonState Right;
            GameButtonState Start;
            GameButtonState Back;
            GameButtonState LeftThumb;
            GameButtonState RightThumb;
            GameButtonState LeftShoulder;
            GameButtonState RightShoulder;
            GameButtonState A;
            GameButtonState B;
            GameButtonState X;
            GameButtonState Y;
        };
    };
};

structdef(GameInput) {
    GameButtonState MouseButtons[5];
    vec3i32 MousePos;
    GameControllerInput Controllers[5];
};

void gameSetup();
void gameUpdateAndRender(GameMemory *memory, GameClocks game_clocks, GameInput *input);
