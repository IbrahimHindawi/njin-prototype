#version 330 core
out vec4 FragColor;

// uniform vec4 ourColor;
uniform float scl;

in vec3 ourColor;
in vec2 TexCoord;

uniform sampler2D ourTexture;

void main()
{
    // scl = 1.0;
    // FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f);
    FragColor = texture(ourTexture, TexCoord) * (vec4(ourColor, 1.0) * vec4(scl, 1.0, 0.0, 1.0)); // ourColor * vec4(scl);
}
