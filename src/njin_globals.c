#define njin_globals
#include "njin_globals.h"

njin_extern  vec2s const slash_timing = {7.f, 40.f};
njin_extern  vec2s const slashf_timing = {13.f, 38.f};
njin_extern  vec2s const slashp_timing = {22.f, 60.f};
njin_extern  vec2s const slasht_timing = {0.f, 60.f};
njin_extern  vec2s const slashu_timing = {15.f, 75.f};

njin_extern f32 gpubuffer_buttons_state[ButtonCount];
njin_extern f32 gpubuffer_buttons_max_state[ButtonCount];

njin_extern i32 EntityHero = 0;

// lightdata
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
