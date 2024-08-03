#include <core.h>

#define internal static
#define local_persist static
#define global static

global f32 vertices[] = {
    -.5f, -.5f, .0f, 
     .5f, -.5f, .0f,
     .0f,  .5f, .0f
};

global const char *vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "void main()\n"
    "{\n"
    "   gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
    "}\0";

global const char *fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "void main()\n"
    "{\n"
    "    FragColor = vec4(1.0f, 1.0f, 0.0f, 1.0f);\n"
    "}\0";

global u32 vao;

global u32 shaderProgram;

