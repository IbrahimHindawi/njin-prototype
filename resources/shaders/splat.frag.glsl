#version 430 core
#define point_lights_count 4

#include "gamma.glsl"
#include "lighting.types.glsl"

in vec3 FragPosWS;
in vec3 Coord;
in vec3 NormalWS;
in vec3 NormalVS;

uniform sampler2D uTex0;
uniform sampler2D uTex1;
uniform sampler2D uTex2;
uniform sampler2D uMask;

uniform float uTiling0 = 10.0;
uniform float uTiling1 = 10.0;
uniform float uTiling2 = 10.0;

uniform Material material;
uniform DirLight dirlight;
uniform PointLight pointlights[point_lights_count];
uniform vec3 viewpos;

#include "lighting.glsl"

out vec4 FragColor;

void main()
{
    vec2 uv = Coord.xy;

    // Albedo textures (these are LINEAR because of GL_SRGB8_ALPHA8)
    vec3 t0 = texture(uTex0, uv * uTiling0).rgb;
    vec3 t1 = texture(uTex1, uv * uTiling1).rgb;
    vec3 t2 = texture(uTex2, uv * uTiling2).rgb;

    vec3 w = texture(uMask, uv).rgb; // mask is linear

    // DO NOT normalize mask → it darkens result
    vec3 albedo = t0 * w.r + t1 * w.g + t2 * w.b;

    // Normal + view vector
    vec3 Nws = normalize(NormalWS);
    vec3 Vws = normalize(viewpos - FragPosWS);

    // Compute lighting (WITHOUT albedo applied)
    vec3 lighting = CalcDirLight(dirlight, Nws, Vws);
    for (int i = 0; i < point_lights_count; i++) {
        lighting += CalcPointLight(pointlights[i], Nws, Vws, FragPosWS);
    }

    // Apply albedo AFTER lighting
    vec3 result = albedo * lighting;

    // FragColor = vec4(linear_to_srgb(result), 1.0);
    FragColor = finalize_image(result, 1.0);
}
