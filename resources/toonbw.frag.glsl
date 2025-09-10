#version 430 core

struct Material {
    sampler2D diffusemap;
    sampler2D specularmap;
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    float shininess;
};

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};

#define point_lights_count 4

out vec4 FragColor;
in vec3 FragPos;
in vec3 Coord;
in vec3 Normal;

uniform Material material; // kept for compatibility
uniform Light     light;   // (unused in this pass)
uniform DirLight  dirlight;
uniform PointLight pointlights[point_lights_count];
uniform vec3 viewpos;

// --- Toon controls (simplified for 2 bands) ---
uniform float uThreshold     = 0.5; // cutoff between black/white (0..1)

// Optional band-edge noise (kept from your shader)
uniform float noiseStrength  = 0.0; // 0 disables distortion
uniform float noiseScale     = 8.0;
uniform float time           = 0.0;

// === FBM NOISE FUNCTIONS ===
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453123);
}
float valueNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}
float fbm(vec2 p) {
    float total = 0.0;
    float amp = 0.5;
    float freq = 1.0;
    for (int i = 0; i < 5; ++i) {
        total += valueNoise(p * freq) * amp;
        freq *= 2.0;
        amp  *= 0.5;
    }
    return total;
}

// === Helpers ===
float dirTerm(vec3 N) {
    vec3 L = normalize(-dirlight.direction);
    return max(dot(N, L), 0.0);
}

float pointTerm(PointLight pl, vec3 N, vec3 P) {
    vec3  L = normalize(pl.position - P);
    float ndotl = max(dot(N, L), 0.0);
    float d = length(pl.position - P);
    float atten = 1.0 / (pl.constant + pl.linear * d + pl.quadratic * d * d);
    // Clamp attenuation so it doesn't overweight
    atten = clamp(atten, 0.0, 1.0);
    return ndotl * atten;
}

void main() {
    vec3 N = normalize(Normal);

    // Collect max lighting term across all lights in [0,1]
    float lit = dirTerm(N);
    for (int i = 0; i < point_lights_count; ++i) {
        lit = max(lit, pointTerm(pointlights[i], N, FragPos));
    }

    // Optional noisy edge to avoid perfectly straight bands (off by default)
    if (noiseStrength > 0.0) {
        float n = fbm(Coord.xy * noiseScale + vec2(time * 0.1, 0.0)); // [0,1]
        lit += (n - 0.5) * noiseStrength;
    }
    lit = clamp(lit, 0.0, 1.0);

    // Two-band quantization: < threshold = black, >= threshold = white
    float band = step(uThreshold, lit);
    vec3 color = vec3(band);

    FragColor = vec4(color, 1.0);
}
