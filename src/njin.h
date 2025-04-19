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

// structdef(vec2) { f32 x; f32 y; };
// structdef(vec3) { f32 x; f32 y; f32 z; };
structdef(vec2i32) { i32 x; i32 y; };
structdef(vec3i32) { i32 x; i32 y; i32 z; };

// f32 vertices[] = {
//     -.5f, -.5f, .0f, 
//      .5f, -.5f, .0f,
//      .0f,  .5f, .0f
// };

// f32 vertices[] = {
//     // positions          // colors           // texture coords
//      0.5f,  0.5f, 0.0f,   1.0f, 0.0f, 0.0f,   1.0f, 1.0f,   // top right
//      0.5f, -0.5f, 0.0f,   0.0f, 1.0f, 0.0f,   1.0f, 0.0f,   // bottom right
//     -0.5f, -0.5f, 0.0f,   0.0f, 0.0f, 1.0f,   0.0f, 0.0f,   // bottom left
//     -0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 0.0f,   0.0f, 1.0f    // top left 
// };

// u32 indices[] = {  
//         0, 1, 3, // first triangle
//         1, 2, 3  // second triangle
// };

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

void gameUpdateAndRender(GameMemory *gamememory, GameClocks gameclocks, GameInput *gameinput, GameViewport gameviewport, Log *gamelog);
