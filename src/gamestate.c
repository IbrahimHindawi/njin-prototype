#include "gamestate.h"
#include "Array_Shader.h"
#include "Array_f32.h"
#include "saha.h"
#include <stdio.h>

// investigate this
// extern Animation AnimationDataArray[6];
extern MeshData MeshDataArray[12];

//-------------------------------------------------------------------------
// entities
//-------------------------------------------------------------------------
i32 entityDataAdd(EntityData *entity_data) {
    i32 old = entity_data->entity_length;
    entity_data->entity_length += 1;
    // debug break if above max cap
    // assert(entity_data->entity_length < entity_data->entity_border);
    if(entity_data->entity_length > entity_data->entity_border) {
        printf("Assertion Failed: entity_length > entity_border!\n");
        __debugbreak();
    }
    return old;
}

//-------------------------------------------------------------------------
// components
//-------------------------------------------------------------------------
AttribState attribStateAlloc(Arena *arena, usize max_capacity) {
    return (AttribState) {
        .health = Array_f32_reserve(arena, max_capacity),
        .maxhealth = Array_f32_reserve(arena, max_capacity),
        .damage = Array_f32_reserve(arena, max_capacity),
        .alive = Array_i8_reserve(arena, max_capacity),
    };
}

GfxState gfxStateAlloc(Arena *arena, usize max_capacity) {
    GfxState gfxstate = {
        .models = Array_mat4s_reserve(arena, max_capacity),
        .positions = Array_vec4s_reserve(arena, max_capacity),
        .rotations = Array_vec4s_reserve(arena, max_capacity),
        .scales = Array_vec4s_reserve(arena, max_capacity),
        .bounding_radii = Array_f32_reserve(arena, max_capacity),
        .vaos = Array_u32_reserve(arena, max_capacity),
        .idxcounts = Array_u32_reserve(arena, max_capacity),
        .shaders = Array_Shader_reserve(arena, max_capacity),
        .textures = Array_u32_reserve(arena, max_capacity),
    };
    return gfxstate;
}

GfxLandscapeState gfxLandscapeStateAlloc(Arena *arena, usize max_capacity) {
    GfxLandscapeState gfxstate = {
        .models = Array_mat4s_reserve(arena, max_capacity),
        .positions = Array_vec4s_reserve(arena, max_capacity),
        .rotations = Array_vec4s_reserve(arena, max_capacity),
        .scales = Array_vec4s_reserve(arena, max_capacity),
        .bounding_radii = Array_f32_reserve(arena, max_capacity),
        .vaos = Array_u32_reserve(arena, max_capacity),
        .idxcounts = Array_u32_reserve(arena, max_capacity),
        .shaders = Array_Shader_reserve(arena, max_capacity),
        .textures_0 = Array_u32_reserve(arena, max_capacity),
        .textures_1 = Array_u32_reserve(arena, max_capacity),
        .textures_2 = Array_u32_reserve(arena, max_capacity),
        .textures_mask = Array_u32_reserve(arena, max_capacity),
    };
    return gfxstate;
}

i32 gfxStateInit(EntityData *entity_data, GfxState *gfxstate, vec4s pos, vec4s rot, vec4s scale, f32 bounding_radius, i32 mesh, i32 shader, i32 tex) {
    i32 entityid = entityDataAdd(entity_data);
    gfxstate->vaos.data[entityid] = MeshDataArray[mesh].vao;
    gfxstate->idxcounts.data[entityid] = MeshDataArray[mesh].indices_count;
    gfxstate->shaders.data[entityid] = ShaderDataArray[shader];
    gfxstate->textures.data[entityid] = TexDataArray[tex];
    gfxstate->positions.data[entityid] = pos; 
    gfxstate->rotations.data[entityid] = rot; 
    gfxstate->scales.data[entityid] = scale; 
    gfxstate->bounding_radii.data[entityid] = bounding_radius;
    return entityid;
}

GfxSkinState gfxSkinStateAlloc(Arena *arena, usize max_capacity) {
    GfxSkinState gfxskinstate = {
        .modelskins = Array_ModelSkin_reserve(arena, max_capacity),
        .models = Array_mat4s_reserve(arena, max_capacity),
        .positions = Array_vec4s_reserve(arena, max_capacity),
        .rotations = Array_vec4s_reserve(arena, max_capacity),
        .scales = Array_vec4s_reserve(arena, max_capacity),
        .shaders = Array_Shader_reserve(arena, max_capacity),
        .textures = Array_u32_reserve(arena, max_capacity),
        .skinnedmeshid = Array_u32_reserve(arena, max_capacity),
    };
    return gfxskinstate;
}

// game
GameState gameStateAlloc(Arena *arena, usize max_capacity) {
    GameState gamestate = {
        .positions = Array_vec4s_reserve(arena, max_capacity), 
        .velocities = Array_vec4s_reserve(arena, max_capacity), 
        .rotations = Array_vec4s_reserve(arena, max_capacity),
        .scales = Array_vec4s_reserve(arena, max_capacity),
        .speeds = Array_f32_reserve(arena, max_capacity),
        .shapes = Array_u32_reserve(arena, max_capacity),
    };
    return gamestate;
}

// actionstatefragment
ActionStateFragment actionstatefragmentInitialize(Animation animation, bool canmove, bool canrotate, DamageType damagetype) {
    ActionStateFragment actionstatefragment = {
        .animationclip = animation,
        .animationcliptime = animation.duration,
        .animationclipframetime = animation.duration / animation.tickspersecond,
        .canmove = canmove,
        .canrotate = canrotate,
        .damagetype = damagetype,
    };
    return actionstatefragment;
}

// actionstate
ActionState actionStateAlloc(Arena *arena, usize max_capacity) {
    ActionState actionstate = {
        .actionstimulus = Array_Action_reserve(arena, max_capacity),
        .actioninflight = Array_Action_reserve(arena, max_capacity),
        .actionactuated = Array_bool_reserve(arena, max_capacity),

        .actiontime = Array_f32_reserve(arena, max_capacity),
        .actionreset = Array_f32_reserve(arena, max_capacity),

        .actionmaincooldown = Array_f32_reserve(arena, max_capacity),
        .actionspecialcooldown = Array_f32_reserve(arena, max_capacity),
        .actiondefensecooldown = Array_f32_reserve(arena, max_capacity),
        .actiondashcooldown = Array_f32_reserve(arena, max_capacity),
        .actionpowercooldown = Array_f32_reserve(arena, max_capacity),
        .actiontraitcooldown = Array_f32_reserve(arena, max_capacity),
        .actionultimatecooldown = Array_f32_reserve(arena, max_capacity),
        .actioninteractcooldown = Array_f32_reserve(arena, max_capacity),
        // .actioncountcooldown = Array_f32_reserve(arena, max_capacity),

        .animationtime = Array_f32_reserve(arena, max_capacity),
        .animationreset = Array_f32_reserve(arena, max_capacity),

        .canmove = Array_bool_reserve(arena, max_capacity),
        .canrotate = Array_bool_reserve(arena, max_capacity),

        .animators = Array_Animator_reserve(arena, max_capacity),
        .animstateinitialized = Array_State_reserve(arena, max_capacity),
        .animstates = Array_State_reserve(arena, max_capacity),
        .actionstates = Array_Action_reserve(arena, max_capacity),
        .actionstatepayloads = Array_ActionStatePayload_reserve(arena, max_capacity),
    };
    // optimize: make 1d array
    for (i32 i = 0; i < max_capacity; ++i) {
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
    actionstate->canrotate.data[entityid] = actionstate->actionstatepayloads.data[entityid].actionstatefragments.data[action].canrotate;
}

// debugstate
DebugState debugStateAlloc(Arena *arena, usize max_capacity) {
    DebugState debugstate = {
        .models = Array_mat4s_reserve(arena, max_capacity),
        .vaos = Array_u32_reserve(arena, max_capacity),
        .idxcounts = Array_u32_reserve(arena, max_capacity),
        .shaders = Array_Shader_reserve(arena, max_capacity),
        .textures = Array_u32_reserve(arena, max_capacity),
    };
    return debugstate;
}

GuiBarsState guibarsStateAlloc(Arena *arena, usize max_capacity) {
    GuiBarsState guibarsstate = {
        .models = Array_mat4s_reserve(arena, max_capacity),
        .textures = Array_u32_reserve(arena, max_capacity),
    };
    return guibarsstate;
}

GuiButtonsState guibuttonsStateAlloc(Arena *arena, usize max_capacity) {
    GuiButtonsState gui_button_state = {
        .models = Array_mat4s_reserve(arena, max_capacity),
        .textures = Array_u32_reserve(arena, max_capacity),
    };
    return gui_button_state;
}
//-------------------------------------------------------------------------
// archetypes
//-------------------------------------------------------------------------
GroundArchetype *groundArchetypeAlloc(Arena *arena, usize max_capacity) {
    GroundArchetype *ground_archetype = arenaPushStruct(arena, GroundArchetype);
    ground_archetype->entity_data.entity_length = 0;
    ground_archetype->entity_data.entity_border = max_capacity;
    ground_archetype->gfxstate = gfxStateAlloc(arena, max_capacity);
    return ground_archetype;
}

LandscapeArchetype *landscapeArchetypeAlloc(Arena *arena, usize max_capacity) {
    LandscapeArchetype *landscape_archetype = arenaPushStruct(arena, LandscapeArchetype);
    landscape_archetype->entity_data.entity_length = 0;
    landscape_archetype->entity_data.entity_border = max_capacity;
    landscape_archetype->gfxstate = gfxLandscapeStateAlloc(arena, max_capacity);
    return landscape_archetype;
}

LightArchetype *lightArchetypeAlloc(Arena *arena, usize max_capacity) {
    LightArchetype *light_archetype = arenaPushStruct(arena, LightArchetype);
    light_archetype->entity_data.entity_length = 0;
    light_archetype->entity_data.entity_border = max_capacity;
    light_archetype->gfxstate = gfxStateAlloc(arena, max_capacity);
    return light_archetype;
}

// staticarchetype
StaticArchetype *staticArchetypeAlloc(Arena *arena, usize max_capacity) {
    StaticArchetype *static_archetype = arenaPushStruct(arena, StaticArchetype);
    static_archetype->entity_data.entity_length = 0;
    static_archetype->entity_data.entity_border = max_capacity;
    static_archetype->gamestate = gameStateAlloc(arena, max_capacity);
    static_archetype->gfxstate = gfxStateAlloc(arena, max_capacity);
    static_archetype->dbgstate = debugStateAlloc(arena, max_capacity);
    return static_archetype;
}

// dynamicarchetype
DynamicArchetype *dynamicArchetypeAlloc(Arena *arena, usize max_capacity) {
    DynamicArchetype *dynamic_archetype = arenaPushStruct(arena, DynamicArchetype);
    dynamic_archetype->entity_data.entity_length = 0;
    dynamic_archetype->entity_data.entity_border = max_capacity;
    dynamic_archetype->gamestate = gameStateAlloc(arena, max_capacity);
    dynamic_archetype->gfxskinstate = gfxSkinStateAlloc(arena, max_capacity);
    dynamic_archetype->attribstate = attribStateAlloc(arena, max_capacity);
    dynamic_archetype->dbgstate = debugStateAlloc(arena, max_capacity);
    dynamic_archetype->actionstate = actionStateAlloc(arena, max_capacity);
    return dynamic_archetype;
}

// guibars archetype
GuiBarsArchetype *guibarsArchetypeAlloc(Arena *arena, usize max_capacity) {
    GuiBarsArchetype *gui_bars_archetype = arenaPushStruct(arena, GuiBarsArchetype);
    gui_bars_archetype->entity_data.entity_length = 0;
    gui_bars_archetype->entity_data.entity_border = max_capacity;
    gui_bars_archetype->guibarsstate = guibarsStateAlloc(arena, max_capacity);
    return gui_bars_archetype;
}

// guibuttons archetype
GuiButtonsArchetype *guibuttonsArchetypeAlloc(Arena *arena, usize max_capacity) {
    GuiButtonsArchetype *gui_buttons_archetype = arenaPushStruct(arena, GuiButtonsArchetype);
    gui_buttons_archetype->entity_data.entity_length = 0;
    gui_buttons_archetype->entity_data.entity_border = max_capacity;
    gui_buttons_archetype->gui_buttons_state = guibuttonsStateAlloc(arena, max_capacity);
    return gui_buttons_archetype;
}

SpriteArchetype *spriteArchetypeAlloc(Arena *arena, usize max_capacity) {
    SpriteArchetype *sprite_archetype = arenaPushStruct(arena, SpriteArchetype);
    sprite_archetype->entity_data.entity_length = 0;
    sprite_archetype->entity_data.entity_border = max_capacity;
    sprite_archetype->models = Array_mat4s_reserve(arena, max_capacity);
    sprite_archetype->textures = Array_u32_reserve(arena, max_capacity);
    sprite_archetype->is_active = Array_bool_reserve(arena, max_capacity);
    sprite_archetype->frame_indices = Array_i32_reserve(arena, max_capacity);
    sprite_archetype->vaos = Array_u32_reserve(arena, max_capacity);
    sprite_archetype->idxcounts = Array_u32_reserve(arena, max_capacity);
    sprite_archetype->shaders = Array_Shader_reserve(arena, max_capacity);
    return sprite_archetype;
}

SlashArchetype *slashArchetypeAlloc(Arena *arena, usize max_capacity) {
    SlashArchetype *slash_archetype = arenaPushStruct(arena, SlashArchetype);
    slash_archetype->entity_data.entity_length = 0;
    slash_archetype->entity_data.entity_border = max_capacity;
    slash_archetype->models = Array_mat4s_reserve(arena, max_capacity);
    slash_archetype->textures = Array_u32_reserve(arena, max_capacity);
    slash_archetype->is_active = Array_bool_reserve(arena, max_capacity);
    slash_archetype->shaders = Array_Shader_reserve(arena, max_capacity);
    slash_archetype->vaos = Array_u32_reserve(arena, max_capacity);
    slash_archetype->idxcounts = Array_u32_reserve(arena, max_capacity);
    slash_archetype->frame_ranges = Array_vec2s_reserve(arena, max_capacity);
    slash_archetype->frame_elapsed_times = Array_f32_reserve(arena, max_capacity);
    return slash_archetype;
}

// guibuttonsarchetype->gui_buttons_state.textures.data[0] = TexDataArray[resource_gui_button_trait];
// guibuttonsarchetype->gui_buttons_state.textures.data[1] = TexDataArray[resource_gui_button_attack];
// guibuttonsarchetype->gui_buttons_state.textures.data[2] = TexDataArray[resource_gui_button_power];
// guibuttonsarchetype->gui_buttons_state.textures.data[3] = TexDataArray[resource_gui_button_special];
// guibuttonsarchetype->gui_buttons_state.textures.data[4] = TexDataArray[resource_gui_button_defense];
// guibuttonsarchetype->gui_buttons_state.textures.data[5] = TexDataArray[resource_gui_button_ultimate];
void guibuttonCopyDataToGPUBuffer(DynamicArchetype *dynamicarchetype, f32 *gpubuffer, i32 gpubufferlen) {
    i32 const heroid = 0;
    // for (i32 i = 0; i < gpubufferlen; ++i) { }
    gpubuffer[0] = dynamicarchetype->actionstate.actiontraitcooldown.data[heroid];
    gpubuffer[1] = dynamicarchetype->actionstate.actionmaincooldown.data[heroid];
    gpubuffer[2] = dynamicarchetype->actionstate.actionpowercooldown.data[heroid];
    gpubuffer[3] = dynamicarchetype->actionstate.actionspecialcooldown.data[heroid];
    gpubuffer[4] = dynamicarchetype->actionstate.actiondefensecooldown.data[heroid];
    gpubuffer[5] = dynamicarchetype->actionstate.actionultimatecooldown.data[heroid];
    gpubuffer[6] = dynamicarchetype->actionstate.actiondashcooldown.data[heroid];
    gpubuffer[7] = dynamicarchetype->actionstate.actioninteractcooldown.data[heroid];
}
