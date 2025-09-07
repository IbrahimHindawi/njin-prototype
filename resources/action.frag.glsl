#version 430 core

out vec4 FragColor;
in vec2 Coord;

uniform sampler2D uTexture;
uniform vec4 Color;
uniform float normalized_value;

void main(void){
    vec3 bgcolor = vec3(0.3, 0.3, 0.3);
    float healthbarmask = 1.0 - float(1.0 - normalized_value < Coord.y);
    FragColor = vec4(mix(bgcolor, vec3(Color), healthbarmask) * vec3(texture(uTexture, Coord)), 1.0);
}
