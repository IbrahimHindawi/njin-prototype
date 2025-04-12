#pragma once

#include "Array_Action.h"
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

#define epsilon 1e-5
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

// typedef struct GameMemory GameMemory;
// struct GameMemory {
//     u64 PermanentStorageSize;
//     void *PermanentStorage;
//     u64 TransientStorageSize;
//     void *TransientStorage;
//     bool Initialized;
// };

typedef struct GameMemory GameMemory;
struct GameMemory {
    Arena permanent;
    Arena transient;
    bool initialized;
};
//-------------------------------------------------------------------------
// entities
//-------------------------------------------------------------------------
#define MaxEntityAllocCount 1024
typedef struct EntityData EntityData;
struct EntityData {
    i32 maxentitycount;
};

i32 entityDataAdd(EntityData *entitydata) {
    i32 old = entitydata->maxentitycount;
    entitydata->maxentitycount += 1;
    return old;
}

//-------------------------------------------------------------------------
// components
//-------------------------------------------------------------------------
typedef struct AttribState AttribState;
struct AttribState {
    Array_f32 health;
    Array_f32 maxhealth;
    Array_f32 damage;
    Array_i8 alive;
};

AttribState attribStateAlloc(Arena *arena, usize alloccount) {
    return (AttribState) {
        .health = Array_f32_reserve(arena, alloccount),
        .maxhealth = Array_f32_reserve(arena, alloccount),
        .damage = Array_f32_reserve(arena, alloccount),
        .alive = Array_i8_reserve(arena, alloccount),
    };
}

typedef struct GfxState GfxState;
struct GfxState {
    Array_mat4s models;
    Array_vec3s positions;
    Array_vec3s rotations;
    Array_vec3s scales;
    // Array_vec3s colors;
    Array_u32 vaos;
    Array_u32 idxcounts;
    Array_Shader shaderPrograms;
    Array_u32 textures;
};

GfxState gfxStateAlloc(Arena *arena, usize alloccount) {
    GfxState gfxstate = {
        .models = Array_mat4s_reserve(arena, alloccount),
        .positions = Array_vec3s_reserve(arena, alloccount),
        .rotations = Array_vec3s_reserve(arena, alloccount),
        .scales = Array_vec3s_reserve(arena, alloccount),
        .vaos = Array_u32_reserve(arena, alloccount),
        .idxcounts = Array_u32_reserve(arena, alloccount),
        .shaderPrograms = Array_Shader_reserve(arena, alloccount),
        .textures = Array_u32_reserve(arena, alloccount),
    };
    return gfxstate;
}

i32 gfxStateInit(EntityData *entitydata, GfxState *gfxstate, vec3s pos, vec3s rot, vec3s scale, i32 mesh, i32 shader, i32 tex) {
    i32 entityid = entityDataAdd(entitydata);
    gfxstate->vaos.data[entityid] = MeshDataArray[mesh].vao;
    gfxstate->idxcounts.data[entityid] = MeshDataArray[mesh].indices_count;
    gfxstate->shaderPrograms.data[entityid] = ShaderDataArray[shader];
    gfxstate->textures.data[entityid] = TexDataArray[tex];
    gfxstate->positions.data[entityid] = pos; 
    gfxstate->rotations.data[entityid] = rot; 
    gfxstate->scales.data[entityid] = scale; 
    return entityid;
}

typedef struct GfxSkinState GfxSkinState;
struct GfxSkinState {
    Array_ModelSkin modelskins;
    Array_mat4s models;
    Array_vec3s positions;
    Array_vec3s rotations;
    Array_vec3s scales;
    Array_Shader shaderPrograms;
    Array_u32 textures;
    Array_u32 skinnedmeshid;
};

GfxSkinState gfxSkinStateAlloc(Arena *arena, usize alloccount) {
    GfxSkinState gfxskinstate = {
        .modelskins = Array_ModelSkin_reserve(arena, alloccount),
        .models = Array_mat4s_reserve(arena, alloccount),
        .positions = Array_vec3s_reserve(arena, alloccount),
        .rotations = Array_vec3s_reserve(arena, alloccount),
        .scales = Array_vec3s_reserve(arena, alloccount),
        .shaderPrograms = Array_Shader_reserve(arena, alloccount),
        .textures = Array_u32_reserve(arena, alloccount),
        .skinnedmeshid = Array_u32_reserve(arena, alloccount),
    };
    return gfxskinstate;
}

typedef struct GameState GameState;
struct GameState {
    Array_vec3s positions;
    Array_vec3s velocities;
    Array_vec3s rotations;
    Array_vec3s scales;
    Array_f32 speeds;
    Array_u32 shapes;
};

GameState gameStateAlloc(Arena *arena, usize alloccount) {
    GameState gamestate = {
        .positions = Array_vec3s_reserve(arena, alloccount), 
        .velocities = Array_vec3s_reserve(arena, alloccount), 
        .rotations = Array_vec3s_reserve(arena, alloccount),
        .scales = Array_vec3s_reserve(arena, alloccount),
        .speeds = Array_f32_reserve(arena, alloccount),
        .shapes = Array_u32_reserve(arena, alloccount),
    };
    return gamestate;
}

// structdef(InputState) {
//     Array_bool attack;
//     Array_vec3s movement;
// };
typedef enum Action Action;
enum Action {
    ActionNone,
    ActionMain,
    ActionSpecial,
    ActionDefense,
    ActionDash,
    ActionPower,
    ActionTrait,
    ActionUltimate,
    ActionInteract,
    ActionCount,
};

typedef enum State State;                                              \
enum State {
    StateIdle,
    StateRun,
    StateAction,
    StateCount,
};

typedef enum DamageType DamageType;
enum DamageType {
    DamageNone,
    DamagePierce,
    DamageCleave,
    DamageRadial,
    DamageCount,
};

typedef struct ActionStateFragment ActionStateFragment;
struct ActionStateFragment {
    Animation animationclip;
    f32 animationcliptime;
    f32 animationclipframetime;
    bool canmove;
    DamageType damagetype;
};

ActionStateFragment actionstatefragmentInitialize(Animation animation, bool canmove, DamageType damagetype) {
    ActionStateFragment actionstatefragment = {
        .animationclip = animation,
        .animationcliptime = animation.duration,
        .animationclipframetime = animation.duration / animation.tickspersecond,
        .canmove = canmove,
        .damagetype = damagetype,
    };
    return actionstatefragment;
}

// typedef ActionStateFragment ActionStatePayload[ActionCount];
// optimize: make 1d array
typedef struct ActionStatePayload ActionStatePayload;
struct ActionStatePayload {
    Array_ActionStateFragment actionstatefragments;
};

typedef struct ActionState ActionState;
struct ActionState {
    Array_Action actionstimulus; // system
    Array_Action actioninflight; // system
    Array_bool actionactuated; // system

    Array_f32 actiontime; // system
    Array_f32 actionreset; // user

    Array_f32 animationtime; // system
    Array_f32 animationreset; // user

    Array_bool canmove; // user

    Array_Animator animators; // user -> currentanimation & currentanimationtime
    Array_State animstateinitialized; // system
    Array_State animstates; // system
    Array_Action actionstates; // system

    Array_ActionStatePayload actionstatepayloads;
};

ActionState actionStateAlloc(Arena *arena, usize alloccount) {
    ActionState actionstate = {
        .actionstimulus = Array_Action_reserve(arena, alloccount),
        .actioninflight = Array_Action_reserve(arena, alloccount),
        .actionactuated = Array_bool_reserve(arena, alloccount),

        .actiontime = Array_f32_reserve(arena, alloccount),
        .actionreset = Array_f32_reserve(arena, alloccount),

        .animationtime = Array_f32_reserve(arena, alloccount),
        .animationreset = Array_f32_reserve(arena, alloccount),

        .canmove = Array_bool_reserve(arena, alloccount),

        .animators = Array_Animator_reserve(arena, alloccount),
        .animstateinitialized = Array_State_reserve(arena, alloccount),
        .animstates = Array_State_reserve(arena, alloccount),
        .actionstates = Array_Action_reserve(arena, alloccount),
        .actionstatepayloads = Array_ActionStatePayload_reserve(arena, alloccount),
    };
    // optimize: make 1d array
    for (i32 i = 0; i < alloccount; ++i) {
        actionstate.actionstatepayloads.data[i].actionstatefragments = Array_ActionStateFragment_reserve(arena, ActionCount);
    }
    return actionstate;
}

void actionstateIntegrate(i32 entityid, ActionState *actionstate, Action action) {
    actionstate->animators.data[entityid].currentanimation = &actionstate->actionstatepayloads.data[entityid].actionstatefragments.data[action].animationclip;
    actionstate->animators.data[entityid].currentanimationtime = actionstate->actionstatepayloads.data[entityid].actionstatefragments.data[action].animationcliptime;
    actionstate->animationreset.data[entityid] = actionstate->actionstatepayloads.data[entityid].actionstatefragments.data[action].animationclipframetime;
    actionstate->actionreset.data[entityid] = actionstate->actionstatepayloads.data[entityid].actionstatefragments.data[action].animationclipframetime * .5f;
    actionstate->canmove.data[entityid] = actionstate->actionstatepayloads.data[entityid].actionstatefragments.data[action].canmove;
}

typedef struct DebugState DebugState;
struct DebugState {
    Array_mat4s models;
    Array_u32 vaos;
    Array_u32 idxcounts;
    Array_Shader shaderPrograms;
    Array_u32 textures;
};

DebugState debugStateAlloc(Arena *arena, usize alloccount) {
    DebugState debugstate = {
        .models = Array_mat4s_reserve(arena, alloccount),
        .vaos = Array_u32_reserve(arena, alloccount),
        .idxcounts = Array_u32_reserve(arena, alloccount),
        .shaderPrograms = Array_Shader_reserve(arena, alloccount),
        .textures = Array_u32_reserve(arena, alloccount),
    };
    return debugstate;
}

typedef struct GuiBarsState GuiBarsState;
struct GuiBarsState {
    Array_mat4s models;
    Array_u32 textures;
};

GuiBarsState guibarsStateAlloc(Arena *arena, usize alloccount) {
    GuiBarsState guibarsstate = {
        // .models = Array_mat4s_reserve(arena, alloccount),
        .models = Array_mat4s_reserve(arena, alloccount),
        .textures = Array_u32_reserve(arena, alloccount),
    };
    return guibarsstate;
}

typedef struct GuiButtonsState GuiButtonsState;
struct GuiButtonsState {
    Array_mat4s models;
    Array_u32 textures;
};

GuiButtonsState guibuttonsStateAlloc(Arena *arena, usize alloccount) {
    GuiButtonsState gui_button_state = {
        // .models = Array_mat4s_reserve(arena, alloccount),
        .models = Array_mat4s_reserve(arena, alloccount),
        .textures = Array_u32_reserve(arena, alloccount),
    };
    return gui_button_state;
}

//-------------------------------------------------------------------------
// archetypes
//-------------------------------------------------------------------------
typedef struct GroundArchetype GroundArchetype;
struct GroundArchetype {
    GfxState gfxstate;
    EntityData entitydata;
};

GroundArchetype *groundArchetypeAlloc(Arena *arena, usize alloccount) {
    GroundArchetype *ground_archetype = malloc(sizeof(GroundArchetype));
    ground_archetype->entitydata.maxentitycount = 0;
    ground_archetype->gfxstate = gfxStateAlloc(arena, alloccount);
    return ground_archetype;
}

typedef struct LightArchetype LightArchetype;
struct LightArchetype {
    GfxState gfxstate;
    EntityData entitydata;
};

LightArchetype *lightArchetypeAlloc(Arena *arena, usize alloccount) {
    LightArchetype *light_archetype = malloc(sizeof(LightArchetype));
    light_archetype->entitydata.maxentitycount = 0;
    light_archetype->gfxstate = gfxStateAlloc(arena, alloccount);
    return light_archetype;
}


typedef struct StaticArchetype StaticArchetype;
struct StaticArchetype {
    GameState gamestate;
    GfxState gfxstate;
    DebugState dbgstate;
    EntityData entitydata;
};

StaticArchetype *staticArchetypeAlloc(Arena *arena, usize alloccount) {
    StaticArchetype *static_archetype = malloc(sizeof(StaticArchetype));
    static_archetype->entitydata.maxentitycount = 0;
    static_archetype->gamestate = gameStateAlloc(arena, alloccount);
    static_archetype->gfxstate = gfxStateAlloc(arena, alloccount);
    static_archetype->dbgstate = debugStateAlloc(arena, alloccount);
    return static_archetype;
}

typedef struct DynamicArchetype DynamicArchetype;
struct DynamicArchetype {
    GameState gamestate;
    // GfxState gfxstate;
    GfxSkinState gfxskinstate;
    AttribState attribstate;
    DebugState dbgstate;
    ActionState actionstate;
    // AiState *ai_state;
    EntityData entitydata;
};

DynamicArchetype *dynamicArchetypeAlloc(Arena *arena, usize alloccount) {
    DynamicArchetype *dynamic_archetype = malloc(sizeof(DynamicArchetype));
    dynamic_archetype->entitydata.maxentitycount = 0;
    dynamic_archetype->gamestate = gameStateAlloc(arena, alloccount);
    dynamic_archetype->gfxskinstate = gfxSkinStateAlloc(arena, alloccount);
    dynamic_archetype->attribstate = attribStateAlloc(arena, alloccount);
    dynamic_archetype->dbgstate = debugStateAlloc(arena, alloccount);
    dynamic_archetype->actionstate = actionStateAlloc(arena, alloccount);
    return dynamic_archetype;
}

typedef struct GuiBarsArchetype GuiBarsArchetype;
struct GuiBarsArchetype {
    GuiBarsState guibarsstate;
    EntityData entitydata;
};

GuiBarsArchetype *guibarsArchetypeAlloc(Arena *arena, usize alloccount) {
    GuiBarsArchetype *guibarsarchetype = malloc(sizeof(GuiBarsArchetype));
    guibarsarchetype->entitydata.maxentitycount = 0;
    guibarsarchetype->guibarsstate = guibarsStateAlloc(arena, alloccount);
    return guibarsarchetype;
}

typedef struct GuiButtonsArchetype GuiButtonsArchetype;
struct GuiButtonsArchetype {
    GuiButtonsState guibarsstate;
    EntityData entitydata;
};

GuiButtonsArchetype *guibuttonsArchetypeAlloc(Arena *arena, usize alloccount) {
    GuiButtonsArchetype *guibarsarchetype = malloc(sizeof(GuiButtonsArchetype));
    guibarsarchetype->entitydata.maxentitycount = 0;
    guibarsarchetype->guibarsstate = guibuttonsStateAlloc(arena, alloccount);
    return guibarsarchetype;
}

typedef struct GameClocks GameClocks;
struct GameClocks {
    u64 timeelapsed;
    f32 deltatime;
    f32 fixedtimestep;
    f32 framespersecond;
};

typedef struct GameViewport GameViewport;
struct GameViewport {
    i32 width;
    i32 height;
};

typedef struct GameButtonState GameButtonState;
struct GameButtonState {
    int HalfTransitionCount;
    bool EndedDown;
};

//---------------------------------------------------------------------------------------------------
// input
//---------------------------------------------------------------------------------------------------
#define AllInputControllersKeyBoolTest(Key) (input->Controllers[0].Key.EndedDown || input->Controllers[1].Key.EndedDown || input->Controllers[2].Key.EndedDown || input->Controllers[3].Key.EndedDown || input->Controllers[4].Key.EndedDown)
#define AllInputControllersKeyAnalogueTest(Key) ((input->Controllers[0].Key > 0) || (input->Controllers[1].Key > 0) || (input->Controllers[2].Key > 0) || (input->Controllers[3].Key > 0) || (input->Controllers[4].Key > 0))
typedef struct GameControllerInput GameControllerInput;
struct GameControllerInput {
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

typedef enum MouseButton MouseButton;
enum MouseButton {
    mouse_left,
    mouse_middle,
    mouse_right,
    mouse_x1,
    mouse_x2,
    mousebutton_count,
};

typedef struct GameInput GameInput;
struct GameInput {
    GameButtonState MouseButtons[5];
    vec3i32 MousePos;
    GameControllerInput Controllers[5];
};

// void gameSetup();
void gameUpdateAndRender(GameMemory *gamememory, GameClocks gameclocks, GameInput *gameinput, GameViewport gameviewport);
