#version 430 core
in vec2 Coord;
out vec4 FragColor;

// uniform sampler2D utexture;
uniform float uTime;

void main() {
    float speed    = 2;   // movement speed
    float sigma    = 0.08;   // Gaussian width
    float hardness = 3.0;    // >1 = sharper drop to black at edges (try 2..6)

    // Center of moving Gaussian (wraps around)
    float center = fract(uTime * speed);
    float dx = fract(Coord.x - center + 0.5) - 0.5;

    // Gaussian shape (spatial)
    float g = exp(-(dx*dx) / (2.0 * sigma * sigma));

    // Screen-space profile: 0 → 1 → 0, then sharpen
    // base parabola
    float p = 4.0 * Coord.x * (1.0 - Coord.x);
    // harder fade to black
    p = pow(clamp(p, 0.0, 1.0), hardness);

    // Final intensity
    float value = g * p;
    FragColor = vec4(value, 0.0, 0.0, value);
}
