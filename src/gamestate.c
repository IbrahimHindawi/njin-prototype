#include "gamestate.h"

// investigate this
// extern Animation AnimationDataArray[6];
extern MeshData MeshDataArray[12];

//-------------------------------------------------------------------------
// entities
//-------------------------------------------------------------------------
i32 entityDataAdd(EntityData *entitydata) {
    i32 old = entitydata->entitycount;
    entitydata->entitycount += 1;
    return old;
}

//-------------------------------------------------------------------------
// components
//-------------------------------------------------------------------------
// attrib
AttribState attribStateAlloc(Arena *arena, usize alloccount) {
    return (AttribState) {
        .health = Array_f32_reserve(arena, alloccount),
        .maxhealth = Array_f32_reserve(arena, alloccount),
        .damage = Array_f32_reserve(arena, alloccount),
        .alive = Array_i8_reserve(arena, alloccount),
    };
}

// gfx
GfxState gfxStateAlloc(Arena *arena, usize alloccount) {
    GfxState gfxstate = {
        .models = Array_mat4s_reserve(arena, alloccount),
        .positions = Array_vec3s_reserve(arena, alloccount),
        .rotations = Array_vec3s_reserve(arena, alloccount),
        .scales = Array_vec3s_reserve(arena, alloccount),
        .bounding_radii = Array_f32_reserve(arena, alloccount),
        .vaos = Array_u32_reserve(arena, alloccount),
        .idxcounts = Array_u32_reserve(arena, alloccount),
        .shaderPrograms = Array_Shader_reserve(arena, alloccount),
        .textures = Array_u32_reserve(arena, alloccount),
    };
    return gfxstate;
}

i32 gfxStateInit(EntityData *entitydata, GfxState *gfxstate, vec3s pos, vec3s rot, vec3s scale, f32 bounding_radius, i32 mesh, i32 shader, i32 tex) {
    i32 entityid = entityDataAdd(entitydata);
    gfxstate->vaos.data[entityid] = MeshDataArray[mesh].vao;
    gfxstate->idxcounts.data[entityid] = MeshDataArray[mesh].indices_count;
    gfxstate->shaderPrograms.data[entityid] = ShaderDataArray[shader];
    gfxstate->textures.data[entityid] = TexDataArray[tex];
    gfxstate->positions.data[entityid] = pos; 
    gfxstate->rotations.data[entityid] = rot; 
    gfxstate->scales.data[entityid] = scale; 
    gfxstate->bounding_radii.data[entityid] = bounding_radius;
    return entityid;
}

// gfxskin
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

// game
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
ActionState actionStateAlloc(Arena *arena, usize alloccount) {
    ActionState actionstate = {
        .actionstimulus = Array_Action_reserve(arena, alloccount),
        .actioninflight = Array_Action_reserve(arena, alloccount),
        .actionactuated = Array_bool_reserve(arena, alloccount),

        .actiontime = Array_f32_reserve(arena, alloccount),
        .actionreset = Array_f32_reserve(arena, alloccount),

        .actionmaincooldown = Array_f32_reserve(arena, alloccount),
        .actionspecialcooldown = Array_f32_reserve(arena, alloccount),
        .actiondefensecooldown = Array_f32_reserve(arena, alloccount),
        .actiondashcooldown = Array_f32_reserve(arena, alloccount),
        .actionpowercooldown = Array_f32_reserve(arena, alloccount),
        .actiontraitcooldown = Array_f32_reserve(arena, alloccount),
        .actionultimatecooldown = Array_f32_reserve(arena, alloccount),
        .actioninteractcooldown = Array_f32_reserve(arena, alloccount),
        .actioncountcooldown = Array_f32_reserve(arena, alloccount),

        .animationtime = Array_f32_reserve(arena, alloccount),
        .animationreset = Array_f32_reserve(arena, alloccount),

        .canmove = Array_bool_reserve(arena, alloccount),
        .canrotate = Array_bool_reserve(arena, alloccount),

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
    actionstate->canrotate.data[entityid] = actionstate->actionstatepayloads.data[entityid].actionstatefragments.data[action].canrotate;
}

// debugstate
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

// guibarsstate
GuiBarsState guibarsStateAlloc(Arena *arena, usize alloccount) {
    GuiBarsState guibarsstate = {
        // .models = Array_mat4s_reserve(arena, alloccount),
        .models = Array_mat4s_reserve(arena, alloccount),
        .textures = Array_u32_reserve(arena, alloccount),
    };
    return guibarsstate;
}

// guibuttonsstate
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
// groundarchetype
GroundArchetype *groundArchetypeAlloc(Arena *arena, usize alloccount) {
    GroundArchetype *ground_archetype = malloc(sizeof(GroundArchetype));
    ground_archetype->entitydata.entitycount = 0;
    ground_archetype->gfxstate = gfxStateAlloc(arena, alloccount);
    return ground_archetype;
}

// lightarchetype
LightArchetype *lightArchetypeAlloc(Arena *arena, usize alloccount) {
    LightArchetype *light_archetype = malloc(sizeof(LightArchetype));
    light_archetype->entitydata.entitycount = 0;
    light_archetype->gfxstate = gfxStateAlloc(arena, alloccount);
    return light_archetype;
}

// staticarchetype
StaticArchetype *staticArchetypeAlloc(Arena *arena, usize alloccount) {
    StaticArchetype *static_archetype = malloc(sizeof(StaticArchetype));
    static_archetype->entitydata.entitycount = 0;
    static_archetype->gamestate = gameStateAlloc(arena, alloccount);
    static_archetype->gfxstate = gfxStateAlloc(arena, alloccount);
    static_archetype->dbgstate = debugStateAlloc(arena, alloccount);
    return static_archetype;
}

// dynamicarchetype
DynamicArchetype *dynamicArchetypeAlloc(Arena *arena, usize alloccount) {
    DynamicArchetype *dynamic_archetype = malloc(sizeof(DynamicArchetype));
    dynamic_archetype->entitydata.entitycount = 0;
    dynamic_archetype->gamestate = gameStateAlloc(arena, alloccount);
    dynamic_archetype->gfxskinstate = gfxSkinStateAlloc(arena, alloccount);
    dynamic_archetype->attribstate = attribStateAlloc(arena, alloccount);
    dynamic_archetype->dbgstate = debugStateAlloc(arena, alloccount);
    dynamic_archetype->actionstate = actionStateAlloc(arena, alloccount);
    return dynamic_archetype;
}

// guibars archetype
GuiBarsArchetype *guibarsArchetypeAlloc(Arena *arena, usize alloccount) {
    GuiBarsArchetype *guibarsarchetype = malloc(sizeof(GuiBarsArchetype));
    guibarsarchetype->entitydata.entitycount = 0;
    guibarsarchetype->guibarsstate = guibarsStateAlloc(arena, alloccount);
    return guibarsarchetype;
}

// guibuttons archetype
GuiButtonsArchetype *guibuttonsArchetypeAlloc(Arena *arena, usize alloccount) {
    GuiButtonsArchetype *guibarsarchetype = malloc(sizeof(GuiButtonsArchetype));
    guibarsarchetype->entitydata.entitycount = 0;
    guibarsarchetype->guibuttonsstate = guibuttonsStateAlloc(arena, alloccount);
    return guibarsarchetype;
}

// guibuttonsarchetype->guibuttonsstate.textures.data[0] = TexDataArray[resource_gui_button_trait];
// guibuttonsarchetype->guibuttonsstate.textures.data[1] = TexDataArray[resource_gui_button_attack];
// guibuttonsarchetype->guibuttonsstate.textures.data[2] = TexDataArray[resource_gui_button_power];
// guibuttonsarchetype->guibuttonsstate.textures.data[3] = TexDataArray[resource_gui_button_special];
// guibuttonsarchetype->guibuttonsstate.textures.data[4] = TexDataArray[resource_gui_button_defense];
// guibuttonsarchetype->guibuttonsstate.textures.data[5] = TexDataArray[resource_gui_button_ultimate];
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
