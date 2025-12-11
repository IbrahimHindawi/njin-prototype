#version 430 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aCoord;

out vec2 Coord;

#include "mvp.uniform.glsl"

void main(void){
	gl_Position = uniform_mvp.proj * uniform_mvp.view * uniform_mvp.model * vec4(vec2(aPos), 0.0, 1.0);
	// gl_Position = uniform_mvp.proj * uniform_mvp.model * vec4(vec2(aPos), 0.0, 1.0);
	// gl_Position = uniform_mvp.model * vec4(vec2(aPos), 0.0, 1.0);
    Coord = aCoord;
}
