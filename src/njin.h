#pragma once
#include <core.h>

f32 vertices[] = {
    -.5f, -.5f, .0f, 
     .5f, -.5f, .0f,
     .0f,  .5f, .0f
};

u32 vao;
u32 shaderProgram;

void gameSetup();
void gameUpdateAndRender();
