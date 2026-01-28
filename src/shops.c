#include "shops.h"
#include "Map_u32.h"
#include "saha.h"
#include "win32_njin.h"
#include "stb_image.h"
#include <stdio.h>
#include <bstrlib.h>
#include "strops.h"

//---------------------------------------------------------------------------------------------------
// shops
//---------------------------------------------------------------------------------------------------

shops_shader njin_res_shader_array[resource_shader_count];
u32 njin_res_tex_array[resource_tex_count];
GLuint ubo_mvp;
GLuint ubo_bones;


void shops_shader_compile_check(u32 shader, const char *shader_source) {
    int success;
    char info_log[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        printf("shader name: %s\n", shader_source);
        glGetShaderInfoLog(shader, 512, NULL, info_log);
        printf("shader compile error:\n%s", info_log);
    }
}

void shops_shader_link_check(u32 shader, const char *shader_source) {
    int success;
    char info_log[512];
    glGetProgramiv(shader, GL_LINK_STATUS, &success);
    if (!success) {
        printf("shader name: %s\n", shader_source);
        glGetProgramInfoLog(shader, 512, NULL, info_log);
        printf("shader link error:\n%s", info_log);
    }
    return;
}

u32 shops_shader_compile(const char* shader_source, GLenum shader_type, const char *shader_path) {
    u32 shader = glCreateShader(shader_type);
    glShaderSource(shader, 1, &shader_source, NULL);
    glCompileShader(shader);
    shops_shader_compile_check(shader, shader_path);
    return shader;
}

u32 shops_shader_link(u32 vertex_shader, u32 fragment_shader, const char *shader_path) {
    u32 shader_program = glCreateProgram();
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    glLinkProgram(shader_program);
    shops_shader_link_check(shader_program, shader_path);
    shops_shader_link_ubos(shader_program);
    return shader_program;
}

void shops_shader_link_ubos(GLuint program) {
    {
        GLuint idx = glGetUniformBlockIndex(program, "MVP");
        if (idx != GL_INVALID_INDEX) {
            glUniformBlockBinding(program, idx, uniform_mvp_binding);
        }
    }
    {
        GLuint idx = glGetUniformBlockIndex(program, "Bones");
        if (idx != GL_INVALID_INDEX) {
            glUniformBlockBinding(program, idx, uniform_bones_binding);
        }
    }
}

void shops_shader_create(memops_arena *arena, i32 *out_shader_id, const char *vs_path, const char *fs_path) {
    const char *include_dir = "./resources/shaders/";
    void *pos = memops_arena_get_pos(arena);

    // Vertex
    platformReadFile(vs_path);
    string8 pre_v = shops_shader_preprocess(arena, fops_buffer, include_dir);
    u32 vs = shops_shader_compile((char*)pre_v.data, GL_VERTEX_SHADER, vs_path);
    // u32 vs = shader_compile(fops_buffer, GL_VERTEX_SHADER);

    // Fragment
    platformReadFile(fs_path);
    string8 pre_f = shops_shader_preprocess(arena, fops_buffer, include_dir);
    u32 fs = shops_shader_compile((char*)pre_f.data, GL_FRAGMENT_SHADER, fs_path);
    // u32 fs = shader_compile(fops_buffer, GL_FRAGMENT_SHADER);

    // NOW we can rewind safely
    memops_arena_set_pos(arena, pos);

    *out_shader_id = shops_shader_link(vs, fs, vs_path);

    glDeleteShader(vs);
    glDeleteShader(fs);
}

string8 shops_shader_preprocess(memops_arena *arena, const char *source, const char *include_dir) {
    string8 out = string8_reserve(arena, 1024);

    const char *p = source;

    while (*p) {

        // Check for "#include"
        if (strncmp(p, "#include", 8) == 0) {
            p += 8;

            // skip space/tabs
            while (*p == ' ' || *p == '\t') p++;

            if (*p == '\"') {
                p++; // skip quote

                const char *name_start = p;
                while (*p && *p != '\"') p++;
                const char *name_end = p;

                u64 len = (u64)(name_end - name_start);

                // extract file name
                string8 filename = string8_copy_from_slice(arena, (u8*)name_start, len);

                // build full path
                string8 fullpath = string8_reserve(arena, len + strlen(include_dir) + 4);
                string8_append_cstr(arena, &fullpath, include_dir);

                // auto-slash only if needed
                if (include_dir[0] && include_dir[strlen(include_dir) - 1] != '/')
                    string8_append_byte(arena, &fullpath, '/');

                string8_append_bytes(arena, &fullpath, filename.data, filename.length);
                string8_append_byte(arena, &fullpath, '\0');

                // read included file
                string8 inc = string8_read_file(arena, (char*)fullpath.data);

                if (!inc.data || inc.length == 0) {
                    printf("ERROR: include file not found: %s\n", fullpath.data);
                    __debugbreak();
                }

                // inject file contents AS-IS
                string8_append_bytes(arena, &out, inc.data, inc.length);

                // skip final quote
                if (*p == '\"') p++;

                // skip newline so the include line itself disappears
                if (*p == '\n') p++;

                continue;
            }
        }

        // Normal character path
        string8_append_byte(arena, &out, (u8)*p);
        p++;
    }

    // null terminate
    string8_append_byte(arena, &out, '\0');
    out.length -= 1;

    return out;
}

void shops_texture_cook(njinTexture *texture, char const *texturepath) { // char const *outbinpath, char const *outmetapath
    stbi_set_flip_vertically_on_load(true);
    texture->data = stbi_load(texturepath, &texture->width, &texture->height, &texture->nchannels, 0);
    if(!texture->data) {
        printf("unable to load texture: %s\n", texturepath);
    }
    if (texture->nchannels != 4) {
        printf("texture must have 4 channels: %s\n", texturepath);
        DebugBreak();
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

void shops_texture_load(njinTexture *texture, char const *texturepath, u32 *textureid) {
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
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8, texture->width, texture->height, 0, GL_RGB, GL_UNSIGNED_BYTE, texture->data);
    GLenum err = glGetError(); if (err != GL_NO_ERROR) { printf("Texture upload FAILED: %s (0x%x)\n", texturepath, err); }
    if (!shops_texture_validate(texturepath)) { printf("FATAL: Texture upload failed: %s\n", texturepath); }
    glGenerateMipmap(GL_TEXTURE_2D);
    fclose(input);
    free(texture->data);
    texture->data = NULL;
    bdestroy(texturepathmut);
}

void shops_texture_load_png(njinTexture *texture, char const *texturepath, u32 *textureid) {
    stbi_set_flip_vertically_on_load(true);

    int w, h, n;
    unsigned char *pixels = stbi_load(texturepath, &w, &h, &n, 4);
    if (!pixels) {
        printf("Failed to load texture: %s\n", texturepath);
        DebugBreak();
        return;
    }

    texture->width = w;
    texture->height = h;
    texture->nchannels = 4; // force RGBA always

    glGenTextures(1, textureid);
    glBindTexture(GL_TEXTURE_2D, *textureid);

    // Internal format:
    // If your engine uses sRGB workflow, use:
    // GL_SRGB8_ALPHA8
    // Otherwise use:
    // GL_RGBA8
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    GLenum err = glGetError(); if (err != GL_NO_ERROR) { printf("Texture upload FAILED: %s (0x%x)\n", texturepath, err); }
    if (!shops_texture_validate(texturepath)) { printf("FATAL: Texture upload failed: %s\n", texturepath); }

    glGenerateMipmap(GL_TEXTURE_2D);

    // Basic sampler params — tweak if needed
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(pixels);
}

void shops_texture_load_png_mask(njinTexture *texture, char const *texturepath, u32 *textureid) {
    stbi_set_flip_vertically_on_load(true);

    int w, h, n;
    unsigned char *pixels = stbi_load(texturepath, &w, &h, &n, 4);
    if (!pixels) {
        printf("Failed to load texture: %s\n", texturepath);
        DebugBreak();
        return;
    }

    texture->width = w;
    texture->height = h;
    texture->nchannels = 4; // force RGBA

    glGenTextures(1, textureid);
    glBindTexture(GL_TEXTURE_2D, *textureid);

    // MASKS MUST BE LINEAR
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    GLenum err = glGetError(); if (err != GL_NO_ERROR) { printf("Texture upload FAILED: %s (0x%x)\n", texturepath, err); }
    if (!shops_texture_validate(texturepath)) { printf("FATAL: Texture upload failed: %s\n", texturepath); }

    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(pixels);
}

void shops_texture_deinitialize(u32 *textureid) {
    if (!textureid || *textureid == 0) return;

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glDeleteTextures(1, textureid);
    *textureid = 0;
}

//// void shops_texture_load_png(njinTexture *texture, char const *texturepath, u32 *textureid) {
////     bstring texturepathmut = bfromcstr(texturepath);
////     // printf("bdata = %s\n", bdata(texturepathmut));
////     i32 dotpos = BSTR_ERR;
////     for (i32 i = 0; i < texturepathmut->slen; i++) {
////         if (bdata(texturepathmut)[i] == '.') {
////             dotpos = i;
////         }
////     }
////     if (dotpos == BSTR_ERR) {
////         printf("path %s does not contain '.'!\n", bdata(texturepathmut));
////     }
////     // texturepathmut = bmidstr(texturepathmut, dotpos, texturepathmut->slen - dotpos);
////     texturepathmut->data[dotpos + 1] = 'm';
////     texturepathmut->data[dotpos + 2] = 't';
////     texturepathmut->data[dotpos + 3] = 'a';
////     int payload[3] = {};
////     FILE *metainput = fopen(bdata(texturepathmut), "rb");
////     assert(metainput);
////     fread(payload, sizeof(i32), 3, metainput);
////     fclose(metainput);
////     texture->width = payload[0];
////     texture->height = payload[1];
////     texture->nchannels = payload[2];
////     texturepathmut->data[dotpos + 1] = 'b';
////     texturepathmut->data[dotpos + 2] = 'i';
////     texturepathmut->data[dotpos + 3] = 'n';
////     FILE *input = fopen(bdata(texturepathmut), "rb");
////     assert(input);
////     if (!input) {
////         printf("unable open cook texture path to read: %s\n", bdata(texturepathmut));
////     }
////     texture->data = malloc(texture->width * texture->height * texture->nchannels);
////     fread(texture->data, sizeof(u8), texture->width * texture->height * texture->nchannels, input);
////     glGenTextures(1, textureid);
////     glBindTexture(GL_TEXTURE_2D, *textureid);
////     glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, texture->width, texture->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, texture->data);
////     glGenerateMipmap(GL_TEXTURE_2D);
////     fclose(input);
////     free(texture->data);
////     texture->data = NULL;
////     bdestroy(texturepathmut);
//// }

// static u64 iter = 0;
i32 shops_shader_uniform_get(memops_arena *arena, shops_shader *shader, const char *uniform_name) {
    i32 *uniform_id = Map_i32_get(arena, &shader->uniforms, uniform_name);
    if (!uniform_id) {
        // iter += 1;
        // printf("[%llu]:id missing\n", iter);
        i32 location = glGetUniformLocation(shader->id, uniform_name);
        Map_i32_set(arena, &shader->uniforms, uniform_name, location);
        uniform_id = Map_i32_get(arena, &shader->uniforms, uniform_name);
    }
    return *uniform_id;
}

void shops_texture_create(u32 *textureid, char *texturepath) {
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

bool shops_texture_validate(char const *texturepath) {
    GLint w = 0;
    GLint h = 0;
    GLint internal = 0;
    GLint red = 0;

    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH,  &w);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &internal);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_RED_SIZE, &red);

    if (w == 0 || h == 0) {
        printf("TEXTURE ERROR: %s → GPU failed to allocate storage\n", texturepath);
        return false;
    }

    if (internal == 0) {
        printf("TEXTURE ERROR: %s → invalid internal format on GPU\n", texturepath);
        return false;
    }

    if (red == 0) {
        printf("TEXTURE ERROR: %s → red channel missing (possible driver fallback texture)\n", texturepath);
        return false;
    }

    return true;
}

void shops_uniform_mvp_bind(GLuint ubo_mvp, mat4s model, mat4s view, mat4s proj) {
    glBindBuffer(GL_UNIFORM_BUFFER, ubo_mvp);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(uniform_mvp),
        &(uniform_mvp){
            .model = model,
            .view  = view,
            .proj  = proj,
        }
    );
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

void shops_uniform_bones_bind(GLuint ubo_bones, const mat4s *bone_mats, i32 bone_count) {
    if (bone_count > 100) bone_count = 100;

    glBindBuffer(GL_UNIFORM_BUFFER, ubo_bones);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(mat4s) * bone_count, bone_mats);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}
