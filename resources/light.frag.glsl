#version 330 core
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

    float constant;
    float linear;
    float quadratic;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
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
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 FragPos);

void main() {
    // ambient
    vec3 AmbientStrength = vec3(0.8f);
    vec3 AmbientColor = light.ambient * material.ambient * AmbientStrength * vec3(texture(material.diffusemap, vec2(Coord)));
    // diffuse
    vec3 DiffuseStrength = vec3(1.0f);
    vec3 Norm = normalize(Normal);
    vec3 LightDir = normalize(light.position - FragPos);
    // vec3 LightDir = normalize(-light.position);
    float Diff = max(dot(Norm, LightDir), 0.0);
    vec3 DiffuseColor = light.diffuse * (Diff * material.diffuse * vec3(texture(material.diffusemap, vec2(Coord)))) * DiffuseStrength;
    // specular
    vec3 SpecularStrength = vec3(1.0f);
    vec3 ViewDir = normalize(viewpos - FragPos);
    vec3 ReflectDir = reflect(-LightDir, Norm);
    float Spec = pow(max(dot(ViewDir, ReflectDir), 0.0f), material.shininess);
    vec3 SpecularColor =  light.specular * (Spec * material.specular * vec3(texture(material.specularmap, vec2(Coord)))) * SpecularStrength;
    // result
    vec3 Result = AmbientColor + DiffuseColor + SpecularColor;
    FragColor = vec4(Result, 1.f);
    // FragColor = texture(material.diffusemap, vec2(Coord)) * vec4(Result, 1.f);
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir) {
    vec3 LightDir = normalize(-light.direction);
    vec3 Norm = normalize(normal);
    // diffuse
    float Diff = max(dot(Norm, LightDir), 0.0);
    // specular
    vec3 ReflectDir = reflect(-LightDir, Norm);
    float Spec = pow(max(dot(viewdir, ReflectDir), 0.0f), material.shininess);
    // result
    vec3 AmbientColor = light.ambient * vec3(texture(material.diffusemap, vec2(Coord)));
    vec3 DiffuseColor = light.diffuse * Diff * vec3(texture(material.diffusemap, vec2(Coord)));
    vec3 SpecularColor = light.specular * Spec * vec3(texture(material.specularmap, vec2(Coord)));
    return AmbientColor + DiffuseColor + SpecularColor;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 FragPos) {
    vec3 LightDir = normalize(light.position - FragPos);
    vec3 Norm = normalize(Normal);
    // diffuse
    float Diff = max(dot(Norm, LightDir), 0.0);
    // specular
    vec3 ReflectDir = reflect(-LightDir, Norm);
    float Spec = pow(max(dot(viewdir, ReflectDir), 0.0f), material.shininess);
    // attenuation
    float Distance = length(light.position - FragPos);
    float Attenuation = 1.0 / (light.constant + light.linear * Distance + light.quadratic * (Distance * Distance)); 
    // result
    vec3 AmbientColor = light.ambient * vec3(texture(material.diffusemap, vec2(Coord)));
    vec3 DiffuseColor = light.diffuse * Diff * vec3(texture(material.diffusemap, vec2(Coord)));
    vec3 SpecularColor = light.specular * Spec * vec3(texture(material.specularmap, vec2(Coord)));
    AmbientColor *= Attenuation;
    DiffuseColor *= Attenuation;
    SpecularColor *= Attenuation;
    return AmbientColor + DiffuseColor + SpecularColor;
}
