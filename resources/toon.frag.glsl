#version 430 core

struct Material { sampler2D diffusemap; sampler2D specularmap; vec3 ambient; vec3 diffuse; vec3 specular; float shininess; };
struct Light     { vec3 position; vec3 ambient; vec3 diffuse; vec3 specular; };
struct DirLight  { vec3 direction; vec3 ambient; vec3 diffuse; vec3 specular; };
struct PointLight{ vec3 position; vec3 ambient; vec3 diffuse; vec3 specular; float constant; float linear; float quadratic; };

#define point_lights_count 4

// === MRT outputs ===
// layout(location = 0) out vec4 OutColor;   // goes to colorTex (RGBA8)
// layout(location = 1) out vec4 OutNormal;  // goes to normalTex (RGB16F), store encoded normal
out vec4 FragColor;

// === Varyings ===
in vec3 FragPosWS;
in vec3 Coord;
in vec3 NormalWS;   // for lighting
in vec3 NormalVS;   // for normal buffer

// === Uniforms ===
uniform Material material;
uniform Light     light;
uniform DirLight  dirlight;
uniform PointLight pointlights[point_lights_count];
uniform vec3 viewpos; // world-space camera position

// --- Toon controls (kept) ---
uniform float uBands         = 3.0;
uniform float uSpecThreshold = 0.5;
uniform float uRimStrength   = 0.0;
uniform float uRimPower      = 2.0;
uniform float noiseStrength  = 0.0;
uniform float noiseScale     = 8.0;
uniform float time           = 0.0;

// === FBM noise (unchanged) ===
float hash(vec2 p){ return fract(sin(dot(p, vec2(127.1,311.7))) * 43758.5453123); }
float valueNoise(vec2 p){
    vec2 i=floor(p), f=fract(p); f=f*f*(3.0-2.0*f);
    float a=hash(i), b=hash(i+vec2(1,0)), c=hash(i+vec2(0,1)), d=hash(i+vec2(1,1));
    return mix(mix(a,b,f.x), mix(c,d,f.x), f.y);
}
float fbm(vec2 p){
    float t=0.0, A=0.5, F=1.0;
    for(int i=0;i<5;++i){ t+=valueNoise(p*F)*A; F*=2.0; A*=0.5; }
    return t;
}
float quantize(float x, float bands){ return floor(x*bands)/bands; }

// === Lighting fns (world-space) ===
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos);

void main() {
    // Your original lighting in WORLD space (unchanged)
    vec3 Nws    = normalize(NormalWS);
    vec3 Vws    = normalize(viewpos - FragPosWS);
    vec3 Result = vec3(0.0);

    Result += CalcDirLight(dirlight, Nws, Vws);
    for (int i = 0; i < point_lights_count; ++i)
        Result += CalcPointLight(pointlights[i], Nws, Vws, FragPosWS);

    // === MRT writes ===
    // OutColor  = vec4(Result, 1.0);
    FragColor = vec4(Result, 1.0);

    // Encode view-space normal into [0,1] for the normalTex
    // vec3 encVS = normalize(NormalVS) * 0.5 + 0.5;
    // OutNormal  = vec4(encVS, 1.0);
}

// === Directional Light ===
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir) {
    vec3 LightDir = normalize(-light.direction);
    vec3 albedo   = texture(material.diffusemap, Coord.xy).rgb;
    vec3 specmap  = texture(material.specularmap, Coord.xy).rgb;

    float NdotL   = max(dot(normal, LightDir), 0.0);
    float fbmNoise = fbm(Coord.xy * noiseScale + vec2(time * 0.1, 0.0));
    NdotL = clamp(NdotL + (fbmNoise - 0.5) * noiseStrength, 0.0, 1.0);
    float Diff    = quantize(NdotL, max(uBands, 1.0));

    vec3  H       = normalize(LightDir + viewdir);
    float NdotH   = max(dot(normal, H), 0.0);
    float Spec    = step(uSpecThreshold, pow(NdotH, max(material.shininess, 1.0)));

    float Rim     = pow(1.0 - max(dot(viewdir, normal), 0.0), uRimPower) * uRimStrength;

    vec3 AmbientColor  = light.ambient  * albedo * material.ambient;
    vec3 DiffuseColor  = light.diffuse  * Diff   * albedo * material.diffuse;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular;
    vec3 RimColor      = light.diffuse  * Rim    * albedo;

    return AmbientColor + DiffuseColor + SpecularColor + RimColor;
}

// === Point Light ===
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos) {
    vec3 albedo   = texture(material.diffusemap, Coord.xy).rgb;
    vec3 specmap  = texture(material.specularmap, Coord.xy).rgb;
    vec3 L        = normalize(light.position - fragpos);

    float NdotL   = max(dot(normal, L), 0.0);
    float fbmNoise = fbm(Coord.xy * noiseScale + vec2(time * 0.1, 0.0));
    NdotL = clamp(NdotL + (fbmNoise - 0.5) * noiseStrength, 0.0, 1.0);
    float Diff    = quantize(NdotL, max(uBands, 1.0));

    vec3  H       = normalize(L + viewdir);
    float NdotH   = max(dot(normal, H), 0.0);
    float Spec    = step(uSpecThreshold, pow(NdotH, max(material.shininess, 1.0)));

    float dist    = length(light.position - fragpos);
    float atten   = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);

    float Rim     = pow(1.0 - max(dot(viewdir, normal), 0.0), uRimPower) * uRimStrength;

    vec3 AmbientColor  = light.ambient  * albedo * material.ambient * atten;
    vec3 DiffuseColor  = light.diffuse  * Diff   * albedo * material.diffuse * atten;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular * atten;
    vec3 RimColor      = light.diffuse  * Rim    * albedo * atten;

    return AmbientColor + DiffuseColor + SpecularColor + RimColor;
}
