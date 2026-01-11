#version 430 core

#define point_lights_count 4

#include "gamma.glsl"
#include "lighting.types.glsl"

in vec3 FragPosWS;
in vec3 Coord;
in vec3 NormalWS;
in vec3 NormalVS;

uniform Material material;
uniform Light light;
uniform DirLight dirlight;
uniform PointLight pointlights[point_lights_count];
uniform vec3 viewpos;

#include "lighting.glsl"

out vec4 FragColor;

// void main() {
//     vec3 Nws = normalize(NormalWS);
//     vec3 Vws = normalize(viewpos - FragPosWS);
//     vec3 result = vec3(0.0);
//     result += CalcDirLight(dirlight, Nws, Vws);
//     for (int i = 0; i < point_lights_count; ++i)
//         result += CalcPointLight(pointlights[i], Nws, Vws, FragPosWS);
//     FragColor = vec4(linear_to_srgb(result), 1.0);
// }

void main() {
    vec3 Nws = normalize(NormalWS);
    vec3 Vws = normalize(viewpos - FragPosWS);
    vec3 result = vec3(0.0);
    result += CalcDirLight(dirlight, Nws, Vws);
    for (int i = 0; i < point_lights_count; ++i) {
        result += CalcPointLight(pointlights[i], Nws, Vws, FragPosWS);
    }

    // FragColor = vec4(linear_to_srgb(result), 1.0);
    FragColor = finalize_image(result, 1.0);
}
