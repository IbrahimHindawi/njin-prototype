#version 430 core

out vec4 FragColor;
in vec2 Coord;

uniform sampler2D utexture;
uniform vec4 Color;

void main(void){
	FragColor = texture(utexture, Coord) * Color;
}
