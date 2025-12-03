#version 430 core

#include "gamma.glsl"

out vec4 FragColor;
in vec3 aCoord;

uniform sampler2D uTexture;
uniform vec4 Color;

void main() {
    vec2 newCoord = vec2(aCoord);
    newCoord.y *= -1.0;

    vec3 tex_lin = srgb_to_linear(texture(uTexture, newCoord * -1.0).rgb);
    vec3 col_lin = srgb_to_linear(Color.rgb);

    vec3 final_lin = tex_lin * col_lin;

    FragColor = vec4(final_lin, Color.a);
}
