#include "shops.h"
#include "win32_njin.h"
#include "stb_image.h"

//---------------------------------------------------------------------------------------------------
// shops
//---------------------------------------------------------------------------------------------------
void shaderCompileCheck(u32 shader) {
    int success;
    char info_log[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, 512, NULL, info_log);
        printf("shader compile error:\n%s", info_log);
    }
}

void shaderLinkCheck(u32 shader) {
    int success;
    char info_log[512];
    glGetProgramiv(shader, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shader, 512, NULL, info_log);
        printf("shader compile error:\n%s", info_log);
    }
    return;
}

u32 shaderCompile(const char* shader_source, GLenum shader_type) {
    u32 shader = glCreateShader(shader_type);
    glShaderSource(shader, 1, &shader_source, NULL);
    glCompileShader(shader);
    shaderCompileCheck(shader);
    return shader;
}

u32 shaderLink(u32 vertex_shader, u32 fragment_shader) {
    u32 shader_program = glCreateProgram();
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    glLinkProgram(shader_program);
    shaderLinkCheck(shader_program);
    return shader_program;
}

void shaderCreate(u32 *out_shader_id, const char *vertex_shader_path, const char *fragment_shader_path) {
    platformReadFile(vertex_shader_path);
    u32 vertex_shader = shaderCompile(fops_buffer, GL_VERTEX_SHADER);
    // printf("%s", fops_buffer);
    platformReadFile(fragment_shader_path);
    u32 fragment_shader = shaderCompile(fops_buffer, GL_FRAGMENT_SHADER);
    // printf("%s", fops_buffer);
    // shader_program = shaderLink(vertex_shader, fragment_shader);
    *out_shader_id = shaderLink(vertex_shader, fragment_shader);
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    return;
}

void textureCreate(u32 *texture, char *texture_path) {
    i32 width;
    i32 height;
    i32 nchannels;
    glGenTextures(1, texture);
    glBindTexture(GL_TEXTURE_2D, *texture);
    stbi_set_flip_vertically_on_load(true);
    u8 *data = stbi_load(texture_path, &width, &height, &nchannels, 0);
    if (data) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    stbi_image_free(data);
    return;
}

