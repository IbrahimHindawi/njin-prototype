#include "shops.h"
#include "Map_u32.h"
#include "win32_njin.h"
#include "stb_image.h"
#include <stdio.h>
#include <bstrlib.h>
#include "strops.h"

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

void shaderCreate(i32 *out_shader_id, const char *vertex_shader_path, const char *fragment_shader_path) {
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

void textureCook(njinTexture *texture, char const *texturepath) { // char const *outbinpath, char const *outmetapath
    stbi_set_flip_vertically_on_load(true);
    texture->data = stbi_load(texturepath, &texture->width, &texture->height, &texture->nchannels, 0);
    if(!texture->data) {
        printf("unable to cook texture: %s\n", texturepath);
    }
    // no need to alloc so much! maybe make this a global pointer
    // and make sure to allocate before processing all textures...
    // arena allocators needed =)
    bstring texturepathmut = bfromcstr(texturepath);
    // printf("bdata = %s\n", bdata(texturepathmut));
    i32 dotpos = BSTR_ERR;
    for (i32 i = 0; i < texturepathmut->slen; i++) {
        if (bdata(texturepathmut)[i] == '.') {
            dotpos = i;
        }
    }
    if (dotpos == BSTR_ERR) {
        printf("path %s does not contain '.'!\n", bdata(texturepathmut));
    }
    // texturepathmut = bmidstr(texturepathmut, dotpos, texturepathmut->slen - dotpos);
    texturepathmut->data[dotpos + 1] = 'b';
    texturepathmut->data[dotpos + 2] = 'i';
    texturepathmut->data[dotpos + 3] = 'n';
    // printf("bdata = %s\n", bdata(texturepathmut));
    FILE *output = fopen(bdata(texturepathmut), "wb");
    assert(output);
    if (output) {
        fwrite(texture->data, sizeof(u8), texture->width * texture->height * texture->nchannels, output);
    } else {
        printf("unable open cook texture path to write: %s\n", texturepath);
    }
    fclose(output);

    texturepathmut->data[dotpos + 1] = 'm';
    texturepathmut->data[dotpos + 2] = 't';
    texturepathmut->data[dotpos + 3] = 'a';
    // printf("bdata = %s\n", bdata(texturepathmut));
    FILE *metadataoutput = fopen(bdata(texturepathmut), "wb");
    assert(metadataoutput);
    if (!metadataoutput) {
        printf("unable open cook texture metadata path to write: %s\n", texturepath);
    }
    i32 payload[3] = { texture->width, texture->height, texture->nchannels };
    fwrite(payload, sizeof(i32), 3, metadataoutput);
    fclose(metadataoutput);

    bdestroy(texturepathmut);
    stbi_image_free(texture->data);
}

void textureLoad(njinTexture *texture, char const *texturepath, u32 *textureid) {
    bstring texturepathmut = bfromcstr(texturepath);
    // printf("bdata = %s\n", bdata(texturepathmut));
    i32 dotpos = BSTR_ERR;
    for (i32 i = 0; i < texturepathmut->slen; i++) {
        if (bdata(texturepathmut)[i] == '.') {
            dotpos = i;
        }
    }
    if (dotpos == BSTR_ERR) {
        printf("path %s does not contain '.'!\n", bdata(texturepathmut));
    }
    // texturepathmut = bmidstr(texturepathmut, dotpos, texturepathmut->slen - dotpos);
    texturepathmut->data[dotpos + 1] = 'm';
    texturepathmut->data[dotpos + 2] = 't';
    texturepathmut->data[dotpos + 3] = 'a';
    int payload[3] = {};
    FILE *metainput = fopen(bdata(texturepathmut), "rb");
    assert(metainput);
    fread(payload, sizeof(i32), 3, metainput);
    fclose(metainput);
    texture->width = payload[0];
    texture->height = payload[1];
    texture->nchannels = payload[2];
    texturepathmut->data[dotpos + 1] = 'b';
    texturepathmut->data[dotpos + 2] = 'i';
    texturepathmut->data[dotpos + 3] = 'n';
    FILE *input = fopen(bdata(texturepathmut), "rb");
    assert(input);
    if (!input) {
        printf("unable open cook texture path to read: %s\n", bdata(texturepathmut));
    }
    texture->data = malloc(texture->width * texture->height * texture->nchannels);
    fread(texture->data, sizeof(u8), texture->width * texture->height * texture->nchannels, input);
    glGenTextures(1, textureid);
    glBindTexture(GL_TEXTURE_2D, *textureid);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, texture->width, texture->height, 0, GL_RGB, GL_UNSIGNED_BYTE, texture->data);
    glGenerateMipmap(GL_TEXTURE_2D);
    fclose(input);
    free(texture->data);
    texture->data = NULL;
    bdestroy(texturepathmut);
}

void textureLoadPNG(njinTexture *texture, char const *texturepath, u32 *textureid) {
    bstring texturepathmut = bfromcstr(texturepath);
    // printf("bdata = %s\n", bdata(texturepathmut));
    i32 dotpos = BSTR_ERR;
    for (i32 i = 0; i < texturepathmut->slen; i++) {
        if (bdata(texturepathmut)[i] == '.') {
            dotpos = i;
        }
    }
    if (dotpos == BSTR_ERR) {
        printf("path %s does not contain '.'!\n", bdata(texturepathmut));
    }
    // texturepathmut = bmidstr(texturepathmut, dotpos, texturepathmut->slen - dotpos);
    texturepathmut->data[dotpos + 1] = 'm';
    texturepathmut->data[dotpos + 2] = 't';
    texturepathmut->data[dotpos + 3] = 'a';
    int payload[3] = {};
    FILE *metainput = fopen(bdata(texturepathmut), "rb");
    assert(metainput);
    fread(payload, sizeof(i32), 3, metainput);
    fclose(metainput);
    texture->width = payload[0];
    texture->height = payload[1];
    texture->nchannels = payload[2];
    texturepathmut->data[dotpos + 1] = 'b';
    texturepathmut->data[dotpos + 2] = 'i';
    texturepathmut->data[dotpos + 3] = 'n';
    FILE *input = fopen(bdata(texturepathmut), "rb");
    assert(input);
    if (!input) {
        printf("unable open cook texture path to read: %s\n", bdata(texturepathmut));
    }
    texture->data = malloc(texture->width * texture->height * texture->nchannels);
    fread(texture->data, sizeof(u8), texture->width * texture->height * texture->nchannels, input);
    glGenTextures(1, textureid);
    glBindTexture(GL_TEXTURE_2D, *textureid);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, texture->width, texture->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, texture->data);
    glGenerateMipmap(GL_TEXTURE_2D);
    fclose(input);
    free(texture->data);
    texture->data = NULL;
    bdestroy(texturepathmut);
}

i32 shaderUniformGet(Arena *arena, Shader *shader, const char *uniform_name) {
    i32 *uniform_id = Map_i32_get(arena, &shader->uniforms, uniform_name);
    if (!uniform_id) {
        i32 location = glGetUniformLocation(shader->id, uniform_name);
        Map_i32_set(arena, &shader->uniforms, uniform_name, location);
        uniform_id = Map_i32_get(arena, &shader->uniforms, uniform_name);
    }
    return *uniform_id;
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
