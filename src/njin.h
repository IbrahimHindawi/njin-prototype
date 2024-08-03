#pragma once
#include <core.h>

structdef(vec2) { f32 x; f32 y; };
structdef(vec3) { f32 x; f32 y; f32 z; };

f32 vertices[] = {
    -.5f, -.5f, .0f, 
     .5f, -.5f, .0f,
     .0f,  .5f, .0f
};

u32 vao;
u32 shaderProgram;

structdef(GameButtonState) {
    int HalfTransitionCount;
    bool EndedDown;
};
structdef(GameControllerInput) {
    bool IsAnalogue;
    vec2 Begin;
    vec2 Min;
    vec2 Max;
    vec2 End;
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
structdef(GameInput) {
    GameControllerInput Controllers[4];
};

void gameSetup();
void gameUpdateAndRender(GameInput *input);
