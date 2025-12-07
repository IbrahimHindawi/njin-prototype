#version 430 core

#include "gamma.glsl"

in vec3 FragPosWS;
in vec3 Coord;
in vec3 NormalWS;
in vec3 NormalVS;

uniform sampler2D uTex0;
uniform sampler2D uTex1;
uniform sampler2D uTex2;
uniform sampler2D uMask;

uniform float uTiling0;
uniform float uTiling1;
uniform float uTiling2;

out vec4 FragColor;

void main() {
    vec2 uv = Coord.xy;

    vec2 uv0 = uv * uTiling0;
    vec2 uv1 = uv * uTiling1;
    vec2 uv2 = uv * uTiling2;

    // mask MUST be uploaded as GL_RGBA8 (NOT sRGB)
    vec4 mask = texture(uMask, uv);

    // textures uploaded as GL_SRGB8_ALPHA8 -> sampler returns linear
    vec3 t0 = texture(uTex0, uv0).rgb;
    vec3 t1 = texture(uTex1, uv1).rgb;
    vec3 t2 = texture(uTex2, uv2).rgb;

    vec3 col =
        t0 * mask.r +
        t1 * mask.g +
        t2 * mask.b;

    vec3 final = linear_to_srgb(col);
    FragColor = vec4(final, 1.0);
}
