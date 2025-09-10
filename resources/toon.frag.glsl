#version 430 core

struct Material {
    sampler2D diffusemap;
    sampler2D specularmap;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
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

uniform Material material;
uniform Light light;
uniform DirLight dirlight;
uniform PointLight pointlights[point_lights_count];
uniform vec3 viewpos;

// --- Toon controls ---
uniform float uBands         = 3.0;
uniform float uSpecThreshold = 0.5;
uniform float uRimStrength   = 0.0;
uniform float uRimPower      = 2.0;
uniform float noiseStrength  = 0.0;  // Strength of FBM distortion
uniform float noiseScale     = 8.0;   // FBM frequency scale
uniform float time           = 0.0;   // For animated noise (optional)

// === FBM NOISE FUNCTIONS ===
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453123);
}

float valueNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f); // smoothstep

    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));

    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p) {
    float total = 0.0;
    float amplitude = 0.5;
    float frequency = 1.0;

    for (int i = 0; i < 5; ++i) {
        total += valueNoise(p * frequency) * amplitude;
        frequency *= 2.0;
        amplitude *= 0.5;
    }

    return total;
}

float quantize(float x, float bands) {
    return floor(x * bands) / bands;
}

// === Lighting Functions ===
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos);

void main() {
    vec3 Norm    = normalize(Normal);
    vec3 ViewDir = normalize(viewpos - FragPos);
    vec3 Result  = vec3(0.0);

    Result += CalcDirLight(dirlight, Norm, ViewDir);
    for (int i = 0; i < point_lights_count; ++i) {
        Result += CalcPointLight(pointlights[i], Norm, ViewDir, FragPos);
    }

    FragColor = vec4(Result, 1.0);
}

// === Directional Light ===
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir) {
    vec3 LightDir = normalize(-light.direction);
    vec3 albedo   = texture(material.diffusemap, Coord.xy).rgb;
    vec3 specmap  = texture(material.specularmap, Coord.xy).rgb;

    float NdotL = max(dot(normal, LightDir), 0.0);
    float fbmNoise = fbm(Coord.xy * noiseScale + vec2(time * 0.1, 0.0));
    NdotL += (fbmNoise - 0.5) * noiseStrength;
    NdotL = clamp(NdotL, 0.0, 1.0);
    float Diff = quantize(NdotL, max(uBands, 1.0));

    vec3  H       = normalize(LightDir + viewdir);
    float NdotH   = max(dot(normal, H), 0.0);
    float specRaw = pow(NdotH, max(material.shininess, 1.0));
    float Spec    = step(uSpecThreshold, specRaw);

    float Rim = pow(1.0 - max(dot(viewdir, normal), 0.0), uRimPower) * uRimStrength;

    vec3 AmbientColor  = light.ambient  * albedo * material.ambient;
    vec3 DiffuseColor  = light.diffuse  * Diff   * albedo * material.diffuse;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular;
    vec3 RimColor      = light.diffuse  * Rim    * albedo;

    return AmbientColor + DiffuseColor + SpecularColor + RimColor;
}

// === Point Light ===
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos) {
    vec3 lightDir = normalize(light.position - fragpos);
    vec3 albedo   = texture(material.diffusemap, Coord.xy).rgb;
    vec3 specmap  = texture(material.specularmap, Coord.xy).rgb;

    float NdotL = max(dot(normal, lightDir), 0.0);
    float fbmNoise = fbm(Coord.xy * noiseScale + vec2(time * 0.1, 0.0));
    NdotL += (fbmNoise - 0.5) * noiseStrength;
    NdotL = clamp(NdotL, 0.0, 1.0);
    float Diff = quantize(NdotL, max(uBands, 1.0));

    vec3  H       = normalize(lightDir + viewdir);
    float NdotH   = max(dot(normal, H), 0.0);
    float specRaw = pow(NdotH, max(material.shininess, 1.0));
    float Spec    = step(uSpecThreshold, specRaw);

    float distance    = length(light.position - fragpos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);

    float Rim = pow(1.0 - max(dot(viewdir, normal), 0.0), uRimPower) * uRimStrength;

    vec3 AmbientColor  = light.ambient  * albedo * material.ambient;
    vec3 DiffuseColor  = light.diffuse  * Diff   * albedo * material.diffuse;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular;
    vec3 RimColor      = light.diffuse  * Rim    * albedo;

    AmbientColor  *= attenuation;
    DiffuseColor  *= attenuation;
    SpecularColor *= attenuation;
    RimColor      *= attenuation;

    return AmbientColor + DiffuseColor + SpecularColor + RimColor;
}
