#version 330 core
out vec4 FragColor;
uniform vec4 ourColor;
uniform float scl;
void main()
{
    // scl = 1.0;
    // FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f);
    FragColor = ourColor * vec4(scl);
}
