#version 430 core

// --- sRGB <-> Linear helpers (IEC 61966-2-1) ---
vec3 srgb_to_linear(vec3 c) {
    bvec3 cutoff = lessThanEqual(c, vec3(0.04045));
    vec3 low  = c / 12.92;
    vec3 high = pow((c + 0.055) / 1.055, vec3(2.4));
    return mix(high, low, vec3(cutoff));
}
vec3 linear_to_srgb(vec3 c) {
    bvec3 cutoff = lessThanEqual(c, vec3(0.0031308));
    vec3 low  = c * 12.92;
    vec3 high = 1.055 * pow(max(c, vec3(0.0)), vec3(1.0/2.4)) - 0.055;
    return clamp(mix(high, low, vec3(cutoff)), 0.0, 1.0);
}

struct Material { sampler2D diffusemap; sampler2D specularmap; vec3 ambient; vec3 diffuse; vec3 specular; float shininess; };
struct Light     { vec3 position; vec3 ambient; vec3 diffuse; vec3 specular; };
struct DirLight  { vec3 direction; vec3 ambient; vec3 diffuse; vec3 specular; };
struct PointLight{ vec3 position; vec3 ambient; vec3 diffuse; vec3 specular; float constant; float linear; float quadratic; };

#define point_lights_count 4

out vec4 FragColor;

// === Varyings ===
in vec3 FragPosWS;
in vec3 Coord;
in vec3 NormalWS;
in vec3 NormalVS;

// === Uniforms ===
uniform Material material;
uniform Light     light;
uniform DirLight  dirlight;
uniform PointLight pointlights[point_lights_count];
uniform vec3 viewpos;

// === Lighting fns (world-space) ===
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos);

void main() {
    vec3 Nws    = normalize(NormalWS);
    vec3 Vws    = normalize(viewpos - FragPosWS);
    vec3 Result = vec3(0.0);

    Result += CalcDirLight(dirlight, Nws, Vws);
    for (int i = 0; i < point_lights_count; ++i)
        Result += CalcPointLight(pointlights[i], Nws, Vws, FragPosWS);

    // Encode final linear color to sRGB for the default framebuffer
    FragColor = vec4(linear_to_srgb(Result), 1.0);
}

// === Directional Light ===
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir) {
    vec3 LightDir = normalize(-light.direction);

    // Decode albedo/specular from sRGB -> linear
    vec3 albedo  = srgb_to_linear(texture(material.diffusemap, Coord.xy).rgb);
    vec3 specmap = srgb_to_linear(texture(material.specularmap, Coord.xy).rgb);

    // diffuse term
    float NdotL  = max(dot(normal, LightDir), 0.0);

    // specular term (Blinn-Phong)
    vec3  H      = normalize(LightDir + viewdir);
    float NdotH  = max(dot(normal, H), 0.0);
    float Spec   = pow(NdotH, max(material.shininess, 1.0));

    // NOTE: light/material colors assumed already in linear space
    vec3 AmbientColor  = light.ambient  * albedo * material.ambient;
    vec3 DiffuseColor  = light.diffuse  * NdotL  * albedo * material.diffuse;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular;

    return AmbientColor + DiffuseColor + SpecularColor;
}

// === Point Light ===
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos) {
    // Decode albedo/specular from sRGB -> linear
    vec3 albedo  = srgb_to_linear(texture(material.diffusemap, Coord.xy).rgb);
    vec3 specmap = srgb_to_linear(texture(material.specularmap, Coord.xy).rgb);

    vec3 L       = normalize(light.position - fragpos);

    // diffuse term
    float NdotL  = max(dot(normal, L), 0.0);

    // specular term (Blinn-Phong)
    vec3  H      = normalize(L + viewdir);
    float NdotH  = max(dot(normal, H), 0.0);
    float Spec   = pow(NdotH, max(material.shininess, 1.0));

    float dist   = length(light.position - fragpos);
    float atten  = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);

    // NOTE: light/material colors assumed already in linear space
    vec3 AmbientColor  = light.ambient  * albedo * material.ambient * atten;
    vec3 DiffuseColor  = light.diffuse  * NdotL  * albedo * material.diffuse * atten;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular * atten;

    return AmbientColor + DiffuseColor + SpecularColor;
}
