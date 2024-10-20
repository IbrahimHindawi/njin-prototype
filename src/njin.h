#pragma once

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <core.h>

#include <glad/gl.h>

#include <cglm/struct.h>
#define HKARRAY_IMPL
// #include <hkArray.h>
#include <hkArray_vec3s.h>
#include <hkArray_versors.h>
#include <hkArray_f32.h>
#include <hkArray_i8.h>
#include <hkArray_u32.h>
#include <hkArray_i32.h>
#include <hkArray_mat4s.h>

structdef(VertexWeight) {
    u32 vertexid;
    f32 weight;
};
#include <hkArray_VertexWeight.h>

structdef(Bone) {
    char *name;
    mat4s offset;
    hkArray_VertexWeight weights;
};
#include <hkArray_Bone.h>

structdef(AnimClipData) {
    const char *name;
    hkArray_vec3s *positions;
    hkArray_versors *rotations;
    hkArray_vec3s *scales;
};
#include <hkArray_AnimClipData.h>

structdef(AnimClips) {
    f64 duration;
    f64 ticksperseconds;
    hkArray_AnimClipData channels;
};

structdef(SkeletalMesh) {
    hkArray_Bone bones;
    hkArray_vec3s vertices;
};

structdef(AnimBone) {
    const char *name;
    mat4s transformation;
    AnimBone *parent;
    AnimBone *children;
};

structdef(AnimScene) {
    AnimBone *rootnode;
    // AnimClips animations;
    AnimClips *animations;
    SkeletalMesh meshbonedata;
};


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

/*
structdef(GameStateArchetype) {

};
*/
#define MaxEntityAllocCount 1024
#define EntityMaxCount 1000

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
    hkArray_u32 vaos;
    hkArray_u32 idxcounts;
    hkArray_u32 shaderPrograms;
    hkArray_u32 textures;
};

GfxState gfxStateAlloc(usize AllocCount) {
    return (GfxState) {
        .models = hkArray_mat4s_create(AllocCount),
        .positions = hkArray_vec3s_create(AllocCount),
        .rotations = hkArray_vec3s_create(AllocCount),
        .scales = hkArray_vec3s_create(AllocCount),
        .vaos = hkArray_u32_create(AllocCount),
        .idxcounts = hkArray_u32_create(AllocCount),
        .shaderPrograms = hkArray_u32_create(AllocCount),
        .textures = hkArray_u32_create(AllocCount),
    };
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
    return (GameState) {
        .positions = hkArray_vec3s_create(AllocCount), 
        .velocities = hkArray_vec3s_create(AllocCount), 
        .rotations = hkArray_vec3s_create(AllocCount),
        .scales = hkArray_vec3s_create(AllocCount),
        .speeds = hkArray_f32_create(AllocCount),
        .shapes = hkArray_u32_create(AllocCount),
    };
}

structdef(DebugState) {
    hkArray_mat4s models;
    hkArray_u32 vaos;
    hkArray_u32 idxcounts;
    hkArray_u32 shaderPrograms;
    hkArray_u32 textures;
};

DebugState debugStateAlloc(usize AllocCount) {
    return (DebugState) {
        .models = hkArray_mat4s_create(AllocCount),
        .vaos = hkArray_u32_create(AllocCount),
        .idxcounts = hkArray_u32_create(AllocCount),
        .shaderPrograms = hkArray_u32_create(AllocCount),
        .textures = hkArray_u32_create(AllocCount),
    };
}

// -------------------------------------------------------------------------
// archetypes
// -------------------------------------------------------------------------
structdef(EntityData) {
    i32 MaxEntityCount;
};

i32 entityDataAdd(EntityData *entity_data) {
    i32 old = entity_data->MaxEntityCount;
    entity_data->MaxEntityCount += 1;
    return old;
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
    // AiState *ai_state;
};

DynamicArchetype *dynamicArchetypeAlloc(usize AllocCount) {
    DynamicArchetype *dynamic_archetype = malloc(sizeof(DynamicArchetype));
    dynamic_archetype->entity_data.MaxEntityCount = 0;
    dynamic_archetype->game_state = gameStateAlloc(AllocCount);
    dynamic_archetype->gfx_state = gfxStateAlloc(AllocCount);
    dynamic_archetype->attrib_state = attribStateAlloc(AllocCount);
    dynamic_archetype->dbg_state = debugStateAlloc(AllocCount);
    return dynamic_archetype;
}

// -------------------------------------------------------------------------
// systems
// -------------------------------------------------------------------------
void collideCirclesSystem(GameState *game_state_a, i32 entity_a, GameState *game_state_b, i32 entity_b) {
    // collisions
    // component0
    f32 r0 = game_state_a->scales.data[entity_a].x;
    vec3s p0 = game_state_a->positions.data[entity_a];

    // component1
    f32 r1 = game_state_b->scales.data[entity_b].x;
    vec3s p1 = game_state_b->positions.data[entity_b];

    vec3s p0p1 = glms_vec3_sub(p0, p1);
    f32 dist = glms_vec3_norm(p0p1);
    f32 r0r1 = r0 + r1;

    localpersist bool coll = false;
    // if (dist < r0r1 && dist != 0.f && entity_a != entity_b) {
    if (dist < r0r1 && dist != 0.f) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // update pos vs vel
        // game_state->velocities.data[entity_a] = glms_vec3_add(game_state->velocities.data[entity_a], impulse_vec);
        game_state_a->positions.data[entity_a] = glms_vec3_add(game_state_a->positions.data[entity_a], impulse_vec);

        // push vector
        // impulse_vec = glms_vec3_scale(impulse_vec, -1.f);
        // impulse_vec = glms_vec3_scale(impulse_vec, game_state_b->speeds.data[entity_b]);
        // game_state_b->positions.data[entity_b] = glms_vec3_add(game_state_b->positions.data[entity_b], impulse_vec);
        // printf("%d, %f\n", coll, dist);
    } else {
        coll = false;
        // printf("%d, %f\n", coll, dist);
    }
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
