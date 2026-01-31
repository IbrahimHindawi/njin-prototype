#pragma once
#include "core.h"

#ifdef njin_globals
    #define njin_extern
#else
    #define njin_extern extern
#endif

typedef enum gops_button_order gops_button_order;
enum gops_button_order {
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

njin_extern vec2s const slash_timing;
njin_extern vec2s const slashf_timing;
njin_extern vec2s const slashp_timing;
njin_extern vec2s const slasht_timing;
njin_extern vec2s const slashu_timing;

njin_extern f32 gpubuffer_buttons_state[ButtonCount];
njin_extern f32 gpubuffer_buttons_max_state[ButtonCount];

njin_extern i32 EntityHero;

// lightdata
#define lights_max_count 4
njin_extern i32 EntityLights[lights_max_count];
njin_extern u32 light_vao;
njin_extern vec4s light_sun_dir;
njin_extern vec4s light_sun_amb;
njin_extern vec4s light_sun_dif;
njin_extern vec4s light_sun_spc;
njin_extern vec4s backgroundcolor;

njin_extern vec4s light_pt_pos0;
njin_extern vec4s light_pt_pos1;
njin_extern vec4s light_pt_pos2;
njin_extern vec4s light_pt_pos3;

njin_extern vec4s archetype_dynamic_initial_positions[1024];

njin_extern u64 njin_log_now;
njin_extern u64 njin_log_after;
