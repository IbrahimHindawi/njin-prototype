#version 330 core
layout (location = 0) in vec3 aPos;
uniform vec3 inputPos;
void main()
{
   gl_Position = vec4(aPos, 1.0);
   gl_Position += vec4(inputPos, 1.0);
}
