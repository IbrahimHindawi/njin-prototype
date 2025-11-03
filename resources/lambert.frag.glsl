
#version 430 core

// -------------------- Material & Lights --------------------
struct Material {
    sampler2D diffusemap;
    sampler2D specularmap;   // unused in Lambert but kept for interface
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;           // unused here
    float shininess;         // unused here
};

struct DirLight  { vec3 direction; vec3 ambient; vec3 diffuse; vec3 specular; };
struct PointLight{
    vec3 position; vec3 ambient; vec3 diffuse; vec3 specular;
    float constant; float linear; float quadratic;
};

#define point_lights_count 4

out vec4 FragColor;

// -------------------- Varyings --------------------
in vec3 FragPosWS;
in vec3 Coord;      // use Coord.xy as UV
in vec3 NormalWS;
in vec3 NormalVS;   // unused here

// -------------------- Uniforms --------------------
uniform Material material;
uniform DirLight  dirlight;
uniform PointLight pointlights[point_lights_count];
uniform vec3 viewpos;        // unused here

uniform float time = 0.0;    // unused debug remainers

// ---- Starfield & mask uniforms kept for interface (unused) ----
uniform float uMaskPower   = 1.0;
uniform float uStarUVScale = 1.0;
uniform float uStarScroll  = 0.5;
uniform vec3  uStarTint    = vec3(1.0);
uniform float uRedTol      = 0.02;
uniform int   uMaskInflate = 0;

// ============================================================
//                        LAMBERT HELPERS
// ============================================================
vec3 CalcDirLambert(DirLight light, vec3 normal, vec3 albedo) {
    vec3 L = normalize(-light.direction);
    float NdotL = max(dot(normal, L), 0.0);

    vec3 ambient = light.ambient * albedo * material.ambient;
    vec3 diffuse = light.diffuse * NdotL * albedo * material.diffuse;

    return ambient + diffuse;
}

vec3 CalcPointLambert(PointLight light, vec3 normal, vec3 fragpos, vec3 albedo) {
    vec3 L = normalize(light.position - fragpos);
    float NdotL = max(dot(normal, L), 0.0);

    float dist  = length(light.position - fragpos);
    float atten = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);

    vec3 ambient = light.ambient * albedo * material.ambient * atten;
    vec3 diffuse = light.diffuse * NdotL * albedo * material.diffuse * atten;

    return ambient + diffuse;
}

// ============================================================
//                          MAIN
// ============================================================
void main() {
    vec2 uv = Coord.xy;
    vec3 albedo = texture(material.diffusemap, uv).rgb;

    vec3 N = normalize(NormalWS);

    vec3 color = vec3(0.0);
    color += CalcDirLambert(dirlight, N, albedo);
    for (int i = 0; i < point_lights_count; ++i) {
        color += CalcPointLambert(pointlights[i], N, FragPosWS, albedo);
    }

    FragColor = vec4(color, 1.0);
}
