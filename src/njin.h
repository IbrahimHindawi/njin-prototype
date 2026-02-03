#pragma once

#include <core.h>
#include "string8.h"

#include "phops.h"
#include "log.h"

typedef struct njin_clocks njin_clocks;
struct njin_clocks {
    u64 timeelapsed;
    f32 deltatime;
    f32 fixedtimestep;
    f32 framespersecond;
};

typedef struct njin_viewport njin_viewport;
struct njin_viewport {
    i32 width;
    i32 height;
};

//---------------------------------------------------------------------------------------------------
// memory
//---------------------------------------------------------------------------------------------------
typedef struct njin_memory njin_memory;
struct njin_memory {
    memops_arena permanent;
    memops_arena transient;
    memops_arena world;
    bool initialized;
};

//---------------------------------------------------------------------------------------------------
// input
//---------------------------------------------------------------------------------------------------
#define AllInputControllersKeyBoolTest(Key) (input->Controllers[0].Key.ended_down || input->Controllers[1].Key.ended_down || input->Controllers[2].Key.ended_down || input->Controllers[3].Key.ended_down || input->Controllers[4].Key.ended_down)
#define AllInputControllersKeyAnalogueTest(Key) ((input->Controllers[0].Key > 0) || (input->Controllers[1].Key > 0) || (input->Controllers[2].Key > 0) || (input->Controllers[3].Key > 0) || (input->Controllers[4].Key > 0))

typedef struct njin_button_state njin_button_state;
struct njin_button_state {
    int half_transition_count;
    bool ended_down;
};

typedef struct njin_game_controller njin_game_controller;
struct njin_game_controller {
    bool IsAnalogue;
    bool IsConnected;
    vec3s StickAverage;
    u8 LeftTrigger;
    u8 RightTrigger;
    union {
        njin_button_state Buttons[14];
        struct {
            njin_button_state Up;
            njin_button_state Down;
            njin_button_state Left;
            njin_button_state Right;
            njin_button_state Start;
            njin_button_state Back;
            njin_button_state LeftThumb;
            njin_button_state RightThumb;
            njin_button_state LeftShoulder;
            njin_button_state RightShoulder;
            njin_button_state A;
            njin_button_state B;
            njin_button_state X;
            njin_button_state Y;
        };
    };
};

typedef enum njin_mouse_button njin_mouse_button;
enum njin_mouse_button {
    mouse_left,
    mouse_middle,
    mouse_right,
    mouse_x1,
    mouse_x2,
    mousebutton_count,
};

typedef struct njin_input njin_input;
struct njin_input {
    njin_button_state MouseButtons[5];
    vec3s MousePos;
    njin_game_controller Controllers[5];
};

static inline bool njin_input_pressed(njin_button_state b) { return (b.half_transition_count > 0) && b.ended_down; }
static inline bool njin_input_released(njin_button_state b) { return (b.half_transition_count > 0) && !b.ended_down; }
static inline bool njin_input_down(njin_button_state b) { return b.ended_down; }

// 

typedef struct njin_framebuffer njin_framebuffer;
struct njin_framebuffer {
    GLuint fbo;
    GLuint color_tex;
    GLuint normal_tex;
    GLuint depth_tex;
    GLuint fsVAO;
};

void njin_fbo_scene_create(GLuint* fbo, GLuint* colorTex, GLuint* normalTex, GLuint* depthTex, int W, int H);
void destroySceneFBO(GLuint* fbo, GLuint* colorTex, GLuint* normalTex, GLuint* depthTex);

void njin_input_process(njin_memory *memory, njin_clocks game_clocks, njin_input *input);
void njin_update_level(njin_memory *memory, njin_clocks game_clocks, njin_input *gameinput, njin_viewport game_viewport, njin_log *game_log);
void njin_render(njin_memory *memory, njin_clocks game_clocks, njin_viewport game_viewport);
void njin_frame(njin_memory *gamememory, njin_clocks game_clocks, njin_input *gameinput, njin_viewport game_viewport, njin_log *game_log, njin_framebuffer *game_framebuffer_payload);
#ifdef njin_ndebug
    #define njin_break() DebugBreak();
#else
    #define njin_break()
#endif
