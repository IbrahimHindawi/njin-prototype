#pragma once

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <cglm/struct.h>
#include <core.h>
#include <hkArray.h>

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

structdef(GameMemory) {
    u64 PermanentStorageSize;
    void *PermanentStorage;
    u64 TransientStorageSize;
    void *TransientStorage;
    bool Initialized;
};

/*
structdef(GameStateArchetype) {

};
*/

structdef(GfxState) {
    hkArray_mat4s models;
    hkArray_vec3s positions;
    hkArray_vec3s velocities;
    hkArray_vec3s rotations;
    hkArray_vec3s scales;
    hkArray_u32 vaos;
    hkArray_u32 idxcounts;
    hkArray_u32 shaderPrograms;
    hkArray_u32 textures;
};

structdef(GameState) {
    mat4s view;
    mat4s proj;
    hkArray_mat4s models;
    hkArray_vec3s positions;
    hkArray_vec3s velocities;
    hkArray_vec3s rotations;
    hkArray_vec3s scales;
    hkArray_f32 angles;
    hkArray_f32 speeds;
    hkArray_u32 vaos;
    hkArray_u32 idxcounts;
    hkArray_u32 shaderPrograms;
    hkArray_u32 textures;
    hkArray_u32 shapes;
};

structdef(GameClocks) {
    u64 TimeElapsed;
};

structdef(GameButtonState) {
    int HalfTransitionCount;
    bool EndedDown;
};

structdef(GameControllerInput) {
    bool IsAnalogue;
    bool IsConnected;
    vec2s StickAverage;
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

structdef(GameInput) {
    GameButtonState MouseButtons[5];
    vec3i32 MousePos;
    GameControllerInput Controllers[5];
};

void gameSetup();
void gameUpdateAndRender(GameMemory *memory, GameClocks game_clocks, GameInput *input);
