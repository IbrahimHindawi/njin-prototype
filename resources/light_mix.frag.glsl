#version 430 core

// -------- sRGB <-> Linear helpers (IEC 61966-2-1) --------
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

// -------------------- Material & Lights --------------------
struct Material {
    sampler2D diffusemap;   // color (authored in sRGB)
    sampler2D specularmap;  // color/intensity (assume sRGB)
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
uniform vec3  uStarTint    = vec3(1.0);  // treat as linear

// ---- Red-only mask controls ----
uniform float uRedTol      = 0.02; // how strict "pure red" is
uniform int   uMaskInflate = 0;    // expand mask by this many texels (0..2 usually)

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
    return col * uStarTint; // stays linear
}

// ============================================================
//                STANDARD BLINN-PHONG LIGHTING
// ============================================================
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir, vec3 albedo_lin, vec3 specmap_lin) {
    vec3 LightDir = normalize(-light.direction);

    float NdotL = max(dot(normal, LightDir), 0.0);

    vec3  H     = normalize(LightDir + viewdir);
    float NdotH = max(dot(normal, H), 0.0);
    float Spec  = pow(NdotH, max(material.shininess, 1.0));

    vec3 AmbientColor  = light.ambient  * albedo_lin * material.ambient;
    vec3 DiffuseColor  = light.diffuse  * NdotL      * albedo_lin * material.diffuse;
    vec3 SpecularColor = light.specular * Spec       * specmap_lin * material.specular;

    return AmbientColor + DiffuseColor + SpecularColor;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos, vec3 albedo_lin, vec3 specmap_lin) {
    vec3 L = normalize(light.position - fragpos);

    float NdotL = max(dot(normal, L), 0.0);

    vec3  H     = normalize(L + viewdir);
    float NdotH = max(dot(normal, H), 0.0);
    float Spec  = pow(NdotH, max(material.shininess, 1.0));

    float dist  = length(light.position - fragpos);
    float atten = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);

    vec3 AmbientColor  = light.ambient  * albedo_lin * material.ambient * atten;
    vec3 DiffuseColor  = light.diffuse  * NdotL      * albedo_lin * material.diffuse * atten;
    vec3 SpecularColor = light.specular * Spec       * specmap_lin * material.specular * atten;

    return AmbientColor + DiffuseColor + SpecularColor;
}

// ============================================================
//                     PURE-RED MASK (NO SEAMS)
// ============================================================
// NOTE: This mask operates in *sRGB* space intentionally,
// so your thresholds keep the same meaning with authored textures.

float isPureRed(vec3 c, float tol) {
    float redHigh  = step(1.0 - tol, c.r);
    float gbLow    = step(max(c.g, c.b), tol);
    float redAhead = step(max(c.g, c.b) + tol, c.r);
    return redHigh * gbLow * redAhead;
}

float PureRedMaskNearest(vec2 uv, float tol, int inflateTexels, sampler2D tex) {
    uv = fract(uv);

    ivec2 size  = textureSize(tex, 0);
    vec2  uvTex = uv * vec2(size);
    ivec2 tc    = ivec2(clamp(floor(uvTex), ivec2(0), size - 1));

    float m = 0.0;
    int r = clamp(inflateTexels, 0, 2);
    for (int dy = -r; dy <= r; ++dy) {
        for (int dx = -r; dx <= r; ++dx) {
            ivec2 t = clamp(tc + ivec2(dx, dy), ivec2(0), size - 1);
            vec3 c  = texelFetch(tex, t, 0).rgb; // keep as sRGB-coded values
            m = max(m, isPureRed(c, tol));
        }
    }
    return m;
}

// ============================================================
//                          MAIN
// ============================================================
void main() {
    vec2 uv = Coord.xy;

    // Filtered samples for shading (decode sRGB -> linear)
    vec3 base_srgb = texture(material.diffusemap,  uv).rgb;
    vec3 spec_srgb = texture(material.specularmap, uv).rgb;
    vec3 base_lin  = srgb_to_linear(base_srgb);
    vec3 spec_lin  = srgb_to_linear(spec_srgb);

    // Unfiltered pure red mask in sRGB space (stable thresholds)
    float pureRedMask = PureRedMaskNearest(uv, uRedTol, uMaskInflate, material.diffusemap);
    float mask = pow(pureRedMask, uMaskPower);

    // Starfield is procedural (already linear)
    vec3 stars_lin = StarfieldUV(uv * 2.0);

    vec3 Nws = normalize(NormalWS);
    vec3 Vws = normalize(viewpos - FragPosWS);

    vec3 lit_lin = vec3(0.0);
    lit_lin += CalcDirLight(dirlight, Nws, Vws, base_lin, spec_lin);
    for (int i = 0; i < point_lights_count; ++i) {
        lit_lin += CalcPointLight(pointlights[i], Nws, Vws, FragPosWS, base_lin, spec_lin);
    }

    // Mix in *linear* space
    vec3 final_lin = mix(lit_lin, stars_lin, mask);

    // Encode to sRGB for default framebuffer write
    FragColor = vec4(linear_to_srgb(final_lin), 1.0);
}
