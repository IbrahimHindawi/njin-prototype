#version 330 core

out vec4 FragColor;
in vec3 Coord;
in vec3 Normal;
in vec3 FragPos;

uniform sampler2D utexture;
uniform vec3 ObjectColor;
uniform vec3 LightColor;
uniform vec3 LightPos;
uniform vec3 ViewPos;

void main() {
    // FragColor = vec4(0.5f, 0.0f, 0.5f, 1.f);
    vec3 newCoord = Coord;
    newCoord.y *= -1.f; // flip texture!
    // FragColor = texture(utexture, newCoord) * ObjectColor * LightColor;
    float AmbientStrength = 0.8f;
    vec3 AmbientColor = vec3(0.7f, 0.9f, 1.0f) * AmbientStrength;
    vec3 Norm = normalize(Normal);
    float SpeculatStrength = 1.0f;
    vec3 ViewDir = normalize(ViewPos - FragPos);
    vec3 LightDir = normalize(LightPos - FragPos);
    vec3 ReflectDir = reflect(-LightDir, Norm);
    float Spec = pow(max(dot(ViewDir, ReflectDir), 0.0f), 32);
    vec3 SpecularColor = SpeculatStrength * Spec * LightColor;
    float Diff = max(dot(Norm, LightDir), 0.0);
    vec3 Diffuse = Diff * LightColor;
    vec3 Result = (AmbientColor + Diffuse + SpecularColor) * ObjectColor;
    // FragColor = vec4(Result, 1.f);
    FragColor = texture(utexture, vec2(newCoord)) * vec4(Result, 1.f);
}
