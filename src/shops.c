#include "shops.h"
#include "win32_njin.h"
#include "stb_image.h"
#include <stdio.h>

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

typedef struct njinTexture njinTexture;
struct njinTexture {
    u8 *data;
    i32 width;
    i32 height;
    i32 nchannels;
};

void textureCook(njinTexture *texture, char const *texturepath, char const *outpath) {
    stbi_set_flip_vertically_on_load(true);
    texture->data = stbi_load(texturepath, &texture->width, &texture->height, &texture->nchannels, 0);
    if(!texture->data) {
        printf("unable to cook texture: %s\n", texturepath);
    }
    FILE *output = fopen(outpath, "wb");
    if (output) {
        fwrite(texture->data, sizeof(u8), texture->width * texture->height * texture->nchannels, output);
    } else {
        printf("unable open cook texture path to write: %s\n", texturepath);
    }
    fclose(output);

    FILE *outputmetadata = fopen("test.meta", "wb");
    i32 payload[3] = { texture->width, texture->height, texture->nchannels };
    fwrite(payload, sizeof(i32), 3, outputmetadata);
    fclose(outputmetadata);

    stbi_image_free(texture->data);
}

void textureLoad(u32 *textureid, njinTexture *texture, char const *inpath) {
    FILE *input = fopen(inpath, "rb");
    if (!input) {
        printf("unable open cook texture path to read: %s\n", inpath);
    }
    texture->data = calloc(texture->width * texture->height * texture->nchannels, sizeof(u8));
    fread(texture->data, sizeof(u8), texture->width * texture->height * texture->nchannels, input);
    glGenTextures(1, textureid);
    glBindTexture(GL_TEXTURE_2D, *textureid);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, texture->width, texture->height, 0, GL_RGB, GL_UNSIGNED_BYTE, texture->data);
    glGenerateMipmap(GL_TEXTURE_2D);
    fclose(input);
    free(texture->data);
    texture->data = NULL;
}

void textureCreate(u32 *textureid, char *texturepath) {
    i32 width;
    i32 height;
    i32 nchannels;
    glGenTextures(1, textureid);
    glBindTexture(GL_TEXTURE_2D, *textureid);
    stbi_set_flip_vertically_on_load(true);
    u8 *data = stbi_load(texturepath, &width, &height, &nchannels, 0);
    if (data) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    stbi_image_free(data);
    return;
}

