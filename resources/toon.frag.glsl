#version 430 core
struct Material {
    sampler2D diffusemap;
    sampler2D specularmap;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess; // still used to shape the spec curve before the hard step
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

// --- Toon controls (tweak in your app) ---
uniform float uBands        = 3.0;   // number of diffuse bands (e.g., 3–5)
uniform float uSpecThreshold = 0.5;  // hard cutoff for spec highlight [0..1]
uniform float uRimStrength   = 0.0;  // 0 to disable, ~0.2 for subtle rim
uniform float uRimPower      = 2.0;  // higher = thinner rim

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos);

float quantize(float x, float bands) {
    return floor(x * bands) / bands;
}

void main() {
    vec3 Norm    = normalize(Normal);
    vec3 ViewDir = normalize(viewpos - FragPos);
    vec3 Result  = vec3(0.0);

    Result = CalcDirLight(dirlight, Norm, ViewDir);
    for (int i = 0; i < point_lights_count; i++) {
        Result += CalcPointLight(pointlights[i], Norm, ViewDir, FragPos);
    }

    FragColor = vec4(Result, 1.0);
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir) {
    vec3 LightDir = normalize(-light.direction);
    vec3 albedo   = vec3(texture(material.diffusemap, vec2(Coord)));
    vec3 specmap  = vec3(texture(material.specularmap, vec2(Coord)));

    // --- Diffuse (toon bands) ---
    float NdotL = max(dot(normal, LightDir), 0.0);
    float Diff  = quantize(NdotL, max(uBands, 1.0));

    // --- Specular (hard toon highlight) ---
    // Use Blinn-Phong to get a stable lobe, then step it.
    vec3  H       = normalize(LightDir + viewdir);
    float NdotH   = max(dot(normal, H), 0.0);
    float specRaw = pow(NdotH, max(material.shininess, 1.0)); // shape with shininess
    float Spec    = step(uSpecThreshold, specRaw);            // hard cutoff

    // --- Optional rim light for stylization ---
    float rim      = pow(1.0 - max(dot(viewdir, normal), 0.0), uRimPower) * uRimStrength;

    vec3 AmbientColor  = light.ambient  * albedo * material.ambient;
    vec3 DiffuseColor  = light.diffuse  * Diff   * albedo * material.diffuse;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular;
    vec3 RimColor      = light.diffuse  * rim    * albedo;

    return AmbientColor + DiffuseColor + SpecularColor + RimColor;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos) {
    vec3  albedo  = vec3(texture(material.diffusemap, vec2(Coord)));
    vec3  specmap = vec3(texture(material.specularmap, vec2(Coord)));

    vec3 lightDir = normalize(light.position - fragpos);

    // --- Diffuse (toon bands) ---
    float NdotL = max(dot(normal, lightDir), 0.0);
    float diff  = quantize(NdotL, max(uBands, 1.0));

    // --- Specular (hard toon highlight) ---
    vec3  H       = normalize(lightDir + viewdir);
    float NdotH   = max(dot(normal, H), 0.0);
    float specRaw = pow(NdotH, max(material.shininess, 1.0));
    float spec    = step(uSpecThreshold, specRaw);

    // --- Attenuation ---
    float distance    = length(light.position - fragpos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    // --- Optional rim light ---
    float rim      = pow(1.0 - max(dot(viewdir, normal), 0.0), uRimPower) * uRimStrength;

    vec3 ambient  = light.ambient  * albedo  * material.ambient;
    vec3 diffuse  = light.diffuse  * diff    * albedo  * material.diffuse;
    vec3 specular = light.specular * spec    * specmap * material.specular;
    vec3 rimcol   = light.diffuse  * rim     * albedo;

    ambient  *= attenuation;
    diffuse  *= attenuation;
    specular *= attenuation;
    rimcol   *= attenuation;

    return ambient + diffuse + specular + rimcol;
}
