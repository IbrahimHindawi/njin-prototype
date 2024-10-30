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

out vec4 FragColor;
in vec3 Coord;
in vec3 Normal;
in vec3 FragPos;

uniform Material material;
uniform Light light;
uniform vec3 ViewPos;

void main() {
    // FragColor = vec4(0.5f, 0.0f, 0.5f, 1.f);
    vec3 newCoord = Coord;
    newCoord.y *= -1.f; // flip texture!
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
    vec3 ViewDir = normalize(ViewPos - FragPos);
    vec3 ReflectDir = reflect(-LightDir, Norm);
    float Spec = pow(max(dot(ViewDir, ReflectDir), 0.0f), material.shininess);
    vec3 SpecularColor =  light.specular * (Spec * material.specular * vec3(texture(material.specularmap, vec2(Coord)))) * SpecularStrength;
    // result
    vec3 Result = AmbientColor + DiffuseColor + SpecularColor;
    FragColor = vec4(Result, 1.f);
    // FragColor = texture(material.diffusemap, vec2(newCoord)) * vec4(Result, 1.f);
}
