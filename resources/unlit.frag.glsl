#version 430 core

out vec4 FragColor;
in vec3 aCoord;

uniform sampler2D uTexture;
uniform vec4 Color;

void main() {
    // FragColor = vec4(0.5f, 0.0f, 0.5f, 1.f);
    vec2 newCoord = vec2(aCoord);
    // newCoord.x *= -1.f;
    newCoord.y *= -1.f; // flip texture!
    FragColor = texture(uTexture, newCoord * -1.f) * Color;
}
