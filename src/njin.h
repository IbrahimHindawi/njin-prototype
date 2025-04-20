#pragma once

#include "Array_Action.h"
#include "stb_image.h"

#include <core.h>
#include <saha.h>
#include <stddef.h>

#include <glad/glad.h>
#include <cglm/struct.h>

#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <bstrlib.h>

#include "gamestate.h"
#include "sops.h"
#include "shops.h"
#include "strops.h"
#include "log.h"

#define epsilon 1e-5
bool f32_ep_eq(f32 x, f32 y);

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
    vec3s MousePos;
    GameControllerInput Controllers[5];
};

void gameUpdateAndRender(GameMemory *gamememory, GameClocks gameclocks, GameInput *gameinput, GameViewport gameviewport, Log *gamelog);
