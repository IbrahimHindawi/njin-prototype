#version 430 core

#include "gamma.glsl"

out vec4 FragColor;
in vec2 Coord;

uniform sampler2D uTexture;
uniform vec4 Color;
uniform float normalized_value;

void main(void) {
    vec3 bgcolor_srgb = vec3(0.3, 0.3, 0.3);
    vec3 color_srgb   = Color.rgb;

    // Texture is already linear because it's GL_SRGB8 / GL_SRGB8_ALPHA8
    vec3 tex_lin = texture(uTexture, Coord).rgb;

    float mask = 1.0 - float(1.0 - normalized_value < Coord.y);

    // Convert UI colors (sRGB literals) to linear
    vec3 bg_lin  = srgb_to_linear(bgcolor_srgb);
    vec3 col_lin = srgb_to_linear(color_srgb);

    // Blend in linear space
    vec3 mix_lin   = mix(bg_lin, col_lin, mask);

    // Multiply by texture (still linear)
    vec3 final_lin = mix_lin * tex_lin;

    // Encode back to sRGB for framebuffer
    FragColor = vec4(linear_to_srgb(final_lin), Color.a);
}
