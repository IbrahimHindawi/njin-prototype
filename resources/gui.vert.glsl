#version 430 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aCoord;

out vec2 Coord;

uniform mat4 model;

void main(void){
	gl_Position = model * vec4(vec2(aPos), 0.0, 1.0);
    Coord = aCoord;
}
