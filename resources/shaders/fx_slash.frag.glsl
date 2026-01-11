#version 430 core

#include "gamma.glsl"

in vec3 Coord;
out vec4 FragColor;

uniform vec4 uColor;

uniform sampler2D uTexture;
uniform float uTime;       // current time
uniform float uStartTime;  // effect start (after anticipation)
uniform float uEndTime;    // effect end (before recovery)

void main() {
    // ---- Parameters ----
    float speed    = 1.0;     // movement speed
    float sigma    = 0.08;    // Gaussian width
    float hardness = 3.0;     // edge falloff control

    // ---- Gaussian Center ----
    float center = fract(uTime * speed);
    float dx = fract(Coord.x - center + 0.5) - 0.5;
    float g = exp(-(dx * dx) / (2.0 * sigma * sigma));

    // ---- Parabola Falloff ----
    float p = 4.0 * Coord.x * (1.0 - Coord.x);
    p = pow(clamp(p, 0.0, 1.0), hardness);

    // ---- Final Value Before Time Gating ----
    float value = g * p;

    // ---- Time Gating: Fade In/Out ----
    float fade = smoothstep(uStartTime, uStartTime + 0.05, uTime) * (1.0 - smoothstep(uEndTime - 0.05, uEndTime, uTime));
    value *= fade;

    // ---- Texture Sample & Output ----
    vec4 tex = texture(uTexture, vec2(Coord));
    // FragColor = vec4(tex.rgb * vec3(uColor.r, uColor.g, uColor.b), tex.a * value);
    FragColor = finalize_image(tex.rgb * vec3(uColor.r, uColor.g, uColor.b), tex.a * value);
}
