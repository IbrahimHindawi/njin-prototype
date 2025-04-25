#version 430 core

out vec4 FragColor;
in vec2 Coord;

uniform sampler2D utexture;
uniform vec4 Color;
uniform float normalized_value;

void main(void){
    // vec3 healthbarcolor = mix(vec3(1.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0), normalized_value);
    vec3 healthbarcolor = vec3(1.0, 0.0, 0.0);
    vec3 bgcolor = vec3(0.1 , 0.1, 0.1);
    float healthbarmask = float(normalized_value < Coord.x);
    FragColor = vec4(mix(bgcolor, vec3(Color), healthbarmask) * vec3(texture(utexture, Coord)), 1.0);
}
