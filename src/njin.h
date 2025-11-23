#pragma once

#include <core.h>
#include <bstrlib.h>
#include "string8.h"
#include "string8_containers.h"
#include "string8slice.h"
#include "string8slice_containers.h"

#include "physics.h"
#include "log.h"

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

//---------------------------------------------------------------------------------------------------
// memory
//---------------------------------------------------------------------------------------------------
typedef struct GameMemory GameMemory;
struct GameMemory {
    Arena permanent;
    Arena transient;
    bool initialized;
};

//---------------------------------------------------------------------------------------------------
// input
//---------------------------------------------------------------------------------------------------
#define AllInputControllersKeyBoolTest(Key) (input->Controllers[0].Key.EndedDown || input->Controllers[1].Key.EndedDown || input->Controllers[2].Key.EndedDown || input->Controllers[3].Key.EndedDown || input->Controllers[4].Key.EndedDown)
#define AllInputControllersKeyAnalogueTest(Key) ((input->Controllers[0].Key > 0) || (input->Controllers[1].Key > 0) || (input->Controllers[2].Key > 0) || (input->Controllers[3].Key > 0) || (input->Controllers[4].Key > 0))

typedef struct GameButtonState GameButtonState;
struct GameButtonState {
    int HalfTransitionCount;
    bool EndedDown;
};

typedef struct GameControllerInput GameControllerInput;
struct GameControllerInput {
    bool IsAnalogue;
    bool IsConnected;
    vec3s StickAverage;
    u8 LeftTrigger;
    u8 RightTrigger;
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
    vec3s MousePos;
    GameControllerInput Controllers[5];
};

typedef struct FramebufferPayload FramebufferPayload;
struct FramebufferPayload {
    GLuint fbo;
    GLuint color_tex;
    GLuint normal_tex;
    GLuint depth_tex;
    GLuint fsVAO;
};

void createSceneFBO(GLuint* fbo, GLuint* colorTex, GLuint* normalTex, GLuint* depthTex, int W, int H);
void destroySceneFBO(GLuint* fbo, GLuint* colorTex, GLuint* normalTex, GLuint* depthTex);

void gameUpdateAndRender(GameMemory *gamememory, GameClocks gameclocks, GameInput *gameinput, GameViewport gameviewport, Log *gamelog, FramebufferPayload *game_framebuffer_payload);
