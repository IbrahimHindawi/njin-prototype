#pragma once

#include <Array.h>
#include <cglm/struct.h>
#include "Array_Mesh.h"
#include "sops.h"
#include <saha.h>
#include "shops.h"


//-------------------------------------------------------------------------
// entities
//-------------------------------------------------------------------------
typedef struct EntityData EntityData;
struct EntityData {
    i32 entity_length;
    i32 entity_border;
};
i32 entityDataAdd(EntityData *entity_data);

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
AttribState attribStateAlloc(Arena *arena, usize max_capacity);

typedef struct GfxState GfxState;
struct GfxState {
    Array_mat4s models;
    Array_vec3s positions;
    Array_vec3s rotations;
    Array_vec3s scales;
    Array_f32 bounding_radii;
    // Array_vec3s colors;
    Array_u32 vaos;
    Array_u32 idxcounts;
    Array_Shader shaders;
    Array_u32 textures;
};
GfxState gfxStateAlloc(Arena *arena, usize max_capacity);
i32 gfxStateInit(EntityData *entity_data, GfxState *gfxstate, vec3s pos, vec3s rot, vec3s scale, f32 bounding_radius, i32 mesh, i32 shader, i32 tex);

typedef struct GfxLandscapeState GfxLandscapeState;
struct GfxLandscapeState {
    Array_mat4s models;
    Array_vec3s positions;
    Array_vec3s rotations;
    Array_vec3s scales;
    Array_f32 bounding_radii;
    // Array_vec3s colors;
    Array_u32 vaos;
    Array_u32 idxcounts;
    Array_Shader shaders;
    Array_u32 textures_0;
    Array_u32 textures_1;
    Array_u32 textures_2;
    Array_u32 textures_mask;
};
GfxLandscapeState gfxLandscapeStateAlloc(Arena *arena, usize max_capacity);

typedef struct GfxSkinState GfxSkinState;
struct GfxSkinState {
    Array_ModelSkin modelskins;
    Array_mat4s models;
    Array_vec3s positions;
    Array_vec3s rotations;
    Array_vec3s scales;
    Array_Shader shaders;
    Array_u32 textures;
    Array_u32 skinnedmeshid;
};
GfxSkinState gfxSkinStateAlloc(Arena *arena, usize max_capacity);

typedef struct GameState GameState;
struct GameState {
    Array_vec3s positions;
    Array_vec3s velocities;
    Array_vec3s rotations;
    Array_vec3s scales;
    Array_f32 speeds;
    Array_u32 shapes;
};
GameState gameStateAlloc(Arena *arena, usize max_capacity);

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
    // f32 cooldown;
    // f32 cooldownreset;
    bool canmove;
    bool canrotate;
    DamageType damagetype;
};
ActionStateFragment actionstatefragmentInitialize(Animation animation, bool canmove, bool canrotate, DamageType damagetype);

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

    Array_f32 actionmaincooldown;
    Array_f32 actionspecialcooldown;
    Array_f32 actiondefensecooldown;
    Array_f32 actiondashcooldown;
    Array_f32 actionpowercooldown;
    Array_f32 actiontraitcooldown;
    Array_f32 actionultimatecooldown;
    Array_f32 actioninteractcooldown;
    // Array_f32 actioncountcooldown;

    Array_f32 animationtime; // system
    Array_f32 animationreset; // user

    Array_bool canmove; // user
    Array_bool canrotate; // user

    Array_Animator animators; // user -> currentanimation & currentanimationtime
    Array_State animstateinitialized; // system
    Array_State animstates; // system
    Array_Action actionstates; // system

    Array_ActionStatePayload actionstatepayloads;
};
ActionState actionStateAlloc(Arena *arena, usize max_capacity);
void actionstateIntegrate(i32 entityid, ActionState *actionstate, Action action);

typedef struct DebugState DebugState;
struct DebugState {
    Array_mat4s models;
    Array_u32 vaos;
    Array_u32 idxcounts;
    Array_Shader shaders;
    Array_u32 textures;
};
DebugState debugStateAlloc(Arena *arena, usize max_capacity);

typedef struct GuiBarsState GuiBarsState;
struct GuiBarsState {
    Array_mat4s models;
    Array_u32 textures;
};
GuiBarsState guibarsStateAlloc(Arena *arena, usize max_capacity);

typedef struct GuiButtonsState GuiButtonsState;
struct GuiButtonsState {
    Array_mat4s models;
    Array_u32 textures;
};
GuiButtonsState guibuttonsStateAlloc(Arena *arena, usize max_capacity);

//-------------------------------------------------------------------------
// archetypes
//-------------------------------------------------------------------------
typedef struct GroundArchetype GroundArchetype;
struct GroundArchetype {
    GfxState gfxstate;
    EntityData entity_data;
};
GroundArchetype *groundArchetypeAlloc(Arena *arena, usize max_capacity);

typedef struct LandscapeArchetype LandscapeArchetype;
struct LandscapeArchetype {
    GfxLandscapeState gfxstate;
    EntityData entity_data;
};
LandscapeArchetype *landscapeArchetypeAlloc(Arena *arena, usize max_capacity);

typedef struct LightArchetype LightArchetype;
struct LightArchetype {
    GfxState gfxstate;
    EntityData entity_data;
};
LightArchetype *lightArchetypeAlloc(Arena *arena, usize max_capacity);

typedef struct StaticArchetype StaticArchetype;
struct StaticArchetype {
    GameState gamestate;
    GfxState gfxstate;
    DebugState dbgstate;
    EntityData entity_data;
};
StaticArchetype *staticArchetypeAlloc(Arena *arena, usize max_capacity);

typedef struct DynamicArchetype DynamicArchetype;
struct DynamicArchetype {
    GameState gamestate;
    // GfxState gfxstate;
    GfxSkinState gfxskinstate;
    AttribState attribstate;
    DebugState dbgstate;
    ActionState actionstate;
    // AiState *ai_state;
    EntityData entity_data;
};
DynamicArchetype *dynamicArchetypeAlloc(Arena *arena, usize max_capacity);

typedef struct GuiBarsArchetype GuiBarsArchetype;
struct GuiBarsArchetype {
    GuiBarsState guibarsstate;
    EntityData entity_data;
};
GuiBarsArchetype *guibarsArchetypeAlloc(Arena *arena, usize max_capacity);

typedef struct GuiButtonsArchetype GuiButtonsArchetype;
struct GuiButtonsArchetype {
    GuiButtonsState gui_buttons_state;
    EntityData entity_data;
};
GuiButtonsArchetype *guibuttonsArchetypeAlloc(Arena *arena, usize max_capacity);
void guibuttonCopyDataToGPUBuffer(DynamicArchetype *dynamicarchetype, f32 *gpubuffer, i32 gpubufferlen);

typedef struct SpriteArchetype SpriteArchetype;
struct SpriteArchetype {
    Array_mat4s models;
    Array_u32 textures;
    Array_bool is_active;
    Array_i32 frame_indices;
    Array_Shader shaders;
    Array_u32 vaos;
    Array_u32 idxcounts;
    EntityData entity_data;
};
SpriteArchetype *spriteArchetypeAlloc(Arena *arena, usize max_capacity);

typedef struct SlashArchetype SlashArchetype;
struct SlashArchetype {
    Array_mat4s models;
    Array_u32 textures;
    Array_bool is_active;
    Array_Shader shaders;
    Array_u32 vaos;
    Array_u32 idxcounts;
    Array_vec2s frame_ranges;
    Array_f32 frame_elapsed_times;
    EntityData entity_data;
};
SlashArchetype *slashArchetypeAlloc(Arena *arena, usize max_capacity);
