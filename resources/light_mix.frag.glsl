#version 430 core

// -------------------- Material & Lights --------------------
struct Material {
    sampler2D diffusemap;
    sampler2D specularmap;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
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
in vec3 NormalVS;

// -------------------- Uniforms --------------------
uniform Material material;
uniform DirLight  dirlight;
uniform PointLight pointlights[point_lights_count];
uniform vec3 viewpos;

uniform float time = 0.0;

// ---- Starfield controls ----
uniform float uMaskPower   = 1.0;  
uniform float uStarUVScale = 1.0;  
uniform float uStarScroll  = 0.5;  
uniform vec3  uStarTint    = vec3(1.0);

// ============================================================
//                         STARFIELD
// ============================================================
#define N_LAYERS 4

mat2 Rot(float a) {
    float s = sin(a), c = cos(a);
    return mat2(c, -s, s, c);
}

float Hash21(vec2 p) {
    p = fract(p*vec2(123.32, 456.21));
    p += dot(p, p+45.32);
    return fract(p.x*p.y);
}

float Star(vec2 uv, float flare) {
    float d = length(uv);
    float m = 0.05 / max(d, 1e-4);

    float rays = max(0., 1.-abs(uv.x*uv.y*1000.));
    m += rays*flare;

    uv *= Rot(3.141592/4.0);
    rays = max(0., 1.-abs(uv.x*uv.y*1000.));
    m += rays*0.3*flare;

    m *= smoothstep(1., .2, d);
    return m;
}

vec3 StarLayer(vec2 uv) {
    vec3 col = vec3(0);

    vec2 gv = fract(uv) - 0.5;
    vec2 id = floor(uv);

    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            vec2 offs = vec2(x, y);
            float n = Hash21(id + offs);
            float size = fract(n * 345.32);

            vec2 jitter = (vec2(n, fract(n*34.0)) - 0.5);
            float star = Star(gv - offs - jitter, smoothstep(.85, .9, size));

            vec3 color = vec3(.2, .5, .8);
            star *= (sin(time*3.0 + n*6.2341) * 0.5 + 1.0);
            col += star * size * color;
        }
    }
    return col;
}

vec3 StarfieldUV(vec2 uvBase) {
    vec2 uv = uvBase * uStarUVScale;

    vec3 col = vec3(0.0);
    for (float i = 0.0; i < 1.0; i += 1.0 / float(N_LAYERS)) {
        float scale = mix(20.0, 0.5, i);
        vec2 scrolled = vec2(uv.x, uv.y + time * uStarScroll);
        col += StarLayer(scrolled * scale) * (i + 0.1);
    }
    return col * uStarTint;
}

// ============================================================
//                STANDARD BLINN-PHONG LIGHTING
// ============================================================
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir, vec3 albedo, vec3 specmap) {
    vec3 LightDir = normalize(-light.direction);

    float NdotL = max(dot(normal, LightDir), 0.0);

    vec3  H     = normalize(LightDir + viewdir);
    float NdotH = max(dot(normal, H), 0.0);
    float Spec  = pow(NdotH, max(material.shininess, 1.0));

    vec3 AmbientColor  = light.ambient  * albedo * material.ambient;
    vec3 DiffuseColor  = light.diffuse  * NdotL  * albedo * material.diffuse;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular;

    return AmbientColor + DiffuseColor + SpecularColor;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos, vec3 albedo, vec3 specmap) {
    vec3 L = normalize(light.position - fragpos);

    float NdotL = max(dot(normal, L), 0.0);

    vec3  H     = normalize(L + viewdir);
    float NdotH = max(dot(normal, H), 0.0);
    float Spec  = pow(NdotH, max(material.shininess, 1.0));

    float dist  = length(light.position - fragpos);
    float atten = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);

    vec3 AmbientColor  = light.ambient  * albedo * material.ambient * atten;
    vec3 DiffuseColor  = light.diffuse  * NdotL  * albedo * material.diffuse * atten;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular * atten;

    return AmbientColor + DiffuseColor + SpecularColor;
}

// ============================================================
//                          MAIN
// ============================================================
void main() {
    vec3 baseRGB  = texture(material.diffusemap,  Coord.xy).rgb;
    vec3 specRGB  = texture(material.specularmap, Coord.xy).rgb;

    // Build a mask: white areas show lit base, black areas show starfield
    float whiteMeasure = max(max(baseRGB.r, baseRGB.g), baseRGB.b);
    float rawMask = 1.0 - whiteMeasure;  
    float mask = pow(clamp(rawMask, 0.0, 1.0), uMaskPower);

    vec3 stars = StarfieldUV(Coord.xy * 2.0);

    vec3 Nws = normalize(NormalWS);
    vec3 Vws = normalize(viewpos - FragPosWS);

    vec3 lit = vec3(0.0);
    lit += CalcDirLight(dirlight, Nws, Vws, baseRGB, specRGB);
    for (int i = 0; i < point_lights_count; ++i) {
        lit += CalcPointLight(pointlights[i], Nws, Vws, FragPosWS, baseRGB, specRGB);
    }

    vec3 finalRGB = mix(lit, stars, mask);

    FragColor  = vec4(finalRGB, 1.0);
}
