#version 430 core

#include "gamma.glsl"

out vec4 FragColor;
in vec2 Coord;

uniform sampler2D uTexture;
uniform vec4 Color;
uniform float normalized_health;

void main(void) {
    vec3 bgcolor_srgb  = vec3(0.01, 0.01, 0.01);
    vec3 color_srgb    = Color.rgb;
    vec3 tex_lin       = texture(uTexture, Coord).rgb;   // already linear (GL_SRGB)
    
    float mask = float(normalized_health > Coord.x);

    // Convert UI colors to linear
    vec3 bg_lin   = srgb_to_linear(bgcolor_srgb);
    vec3 col_lin  = srgb_to_linear(color_srgb);

    // Mix in linear space
    vec3 mix_lin   = mix(bg_lin, col_lin, mask);

    // Multiply by texture (still linear)
    vec3 final_lin = mix_lin * tex_lin;

    // Encode to sRGB for framebuffer
    FragColor = vec4(linear_to_srgb(final_lin), Color.a);
}
