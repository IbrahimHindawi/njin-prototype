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
in vec3 Coord;
in vec3 Normal;
in vec3 FragPos;

uniform Material material;
uniform Light light;
uniform DirLight dirlight;
uniform PointLight pointlights[point_lights_count];
uniform vec3 viewpos;

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos);

void main() {
    vec3 Norm = normalize(Normal);
    vec3 ViewDir = normalize(viewpos - FragPos);
    vec3 Result = vec3(0.f);
    Result = CalcDirLight(dirlight, Norm, ViewDir);
    for (int i = 0; i < point_lights_count; i++) {
        Result += CalcPointLight(pointlights[i], Norm, ViewDir, FragPos);
    }
    // vec3 Result = CalcPointLight(pointlights[0], Norm, ViewDir, FragPos);
    FragColor = vec4(Result, 1.0f);
}

// void main() {
//     FragColor = vec4(0.f, 0.f, 0.f, 1.f);
// }

// void main() {
//     // ambient
//     vec3 AmbientStrength = vec3(0.8f);
//     vec3 AmbientColor = light.ambient * material.ambient * AmbientStrength * vec3(texture(material.diffusemap, vec2(Coord)));
//     // diffuse
//     vec3 DiffuseStrength = vec3(1.0f);
//     vec3 Norm = normalize(Normal);
//     vec3 LightDir = normalize(light.position - FragPos);
//     // vec3 LightDir = normalize(-light.position);
//     float Diff = max(dot(Norm, LightDir), 0.0);
//     vec3 DiffuseColor = light.diffuse * (Diff * material.diffuse * vec3(texture(material.diffusemap, vec2(Coord)))) * DiffuseStrength;
//     // specular
//     vec3 SpecularStrength = vec3(1.0f);
//     vec3 ViewDir = normalize(viewpos - FragPos);
//     vec3 ReflectDir = reflect(-LightDir, Norm);
//     float Spec = pow(max(dot(ViewDir, ReflectDir), 0.0f), material.shininess);
//     vec3 SpecularColor =  light.specular * (Spec * material.specular * vec3(texture(material.specularmap, vec2(Coord)))) * SpecularStrength;
//     // result
//     vec3 Result = AmbientColor + DiffuseColor + SpecularColor;
//     FragColor = vec4(Result, 1.f);
//     // FragColor = texture(material.diffusemap, vec2(Coord)) * vec4(Result, 1.f);
// }

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir) {
    vec3 LightDir = normalize(-light.direction);
    // diffuse
    float Diff = max(dot(normal, LightDir), 0.0f);
    // specular
    vec3 ReflectDir = reflect(-LightDir, normal);
    float Spec = pow(max(dot(viewdir, ReflectDir), 0.0f), material.shininess);
    // result
    vec3 AmbientColor = light.ambient * vec3(texture(material.diffusemap, vec2(Coord))) * material.ambient;
    vec3 DiffuseColor = light.diffuse * Diff * vec3(texture(material.diffusemap, vec2(Coord))) * material.diffuse;
    vec3 SpecularColor = light.specular * Spec * vec3(texture(material.specularmap, vec2(Coord))) * material.specular;
    return AmbientColor + DiffuseColor + SpecularColor;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos) {
    vec3 lightDir = normalize(light.position - fragpos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0f);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewdir, reflectDir), 0.0f), material.shininess);
    // attenuation
    float distance    = length(light.position - fragpos);
    float attenuation = 1.0f / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    // combine results
    vec3 ambient  = light.ambient  * vec3(texture(material.diffusemap, vec2(Coord))) * material.ambient;
    vec3 diffuse  = light.diffuse  * diff * vec3(texture(material.diffusemap, vec2(Coord))) * material.diffuse;
    vec3 specular = light.specular * spec * vec3(texture(material.specularmap, vec2(Coord))) * material.specular;
    ambient  *= attenuation;
    diffuse  *= attenuation;
    specular *= attenuation;
    return (ambient + diffuse + specular);
}
