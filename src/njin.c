#include "njin.h"
#include "win32_njin.h"
#include <glad/gl.h>

#include "models/circle.h"
#define TotalEntityCount 32
#define EntityIdHero 0
#define EntityIdStatic 1

// sops
//---------------------------------------------------------------------------------------------------
enum MeshName {
    Circle,
    MeshCount
};

structdef(MeshRawData) {
    f32 *vertices;
    u32 vertices_count;
    u32 *indices;
    u32 indices_count;
};

MeshRawData MeshRawDataArray[MeshCount];
u32 MeshVAOArray[MeshCount];

MeshRawData MeshDataInitialize(f32 *vertices, u32 vertices_count, u32 *indices, u32 indices_count) {
    MeshRawData result = {0};
    result.vertices = vertices;
    result.vertices_count = vertices_count;
    result.indices = indices;
    result.indices_count = indices_count;
    return result;
}

void MeshVAOGen(u32 *vao, MeshRawData *mesh_data) {
    u32 vbo = 0;
    u32 ebo = 0;

    glGenVertexArrays(1, vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(*vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh_data->vertices_count * sizeof(f32), mesh_data->vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh_data->indices_count * sizeof(i32), mesh_data->indices, GL_STATIC_DRAW);

    // pos
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(f32), (void*)0);
    glEnableVertexAttribArray(0);  

    // tex
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(f32), (void*)(sizeof(f32) * 3));
    glEnableVertexAttribArray(1);  

    // nor
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(f32), (void*)(sizeof(f32) * 6));
    glEnableVertexAttribArray(2);  

    return;
}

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

void shaderCreate(u32 *shader_id, const char *vertex_shader_path, const char *fragment_shader_path) {
    platformReadFile(vertex_shader_path);
    u32 vertex_shader = shaderCompile(fops_buffer, GL_VERTEX_SHADER);
    // printf("%s", fops_buffer);
    platformReadFile(fragment_shader_path);
    u32 fragment_shader = shaderCompile(fops_buffer, GL_FRAGMENT_SHADER);
    // printf("%s", fops_buffer);
    // shader_program = shaderLink(vertex_shader, fragment_shader);
    *shader_id = shaderLink(vertex_shader, fragment_shader);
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
    u8 *data = stbi_load(texture_path, &width, &height, &nchannels, 0);
    if (data) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    stbi_image_free(data);
    return;
}

// game
//---------------------------------------------------------------------------------------------------
void gameUpdateAndRender(GameMemory *memory, GameClocks game_clocks, GameInput *input) {
    // memory is zero
    GameState *game_state = memory->PermanentStorage;
    if (!memory->Initialized) {
        memory->Initialized = true;

        game_state->models = hkArray_mat4s_create(TotalEntityCount);
        game_state->positions = hkArray_vec3s_create(TotalEntityCount); 
        game_state->rotations = hkArray_vec3s_create(TotalEntityCount); 
        game_state->scales = hkArray_vec3s_create(TotalEntityCount); 
        game_state->angles = hkArray_f32_create(TotalEntityCount);   
        game_state->vaos = hkArray_u32_create(TotalEntityCount);  
        game_state->shaderPrograms = hkArray_u32_create(TotalEntityCount);
        game_state->textures = hkArray_u32_create(TotalEntityCount);   

        MeshRawDataArray[Circle] = MeshDataInitialize(circle_vertices, sizeofarray(circle_vertices), circle_indices, sizeofarray(circle_indices));
        MeshVAOGen(&MeshVAOArray[Circle], &MeshRawDataArray[Circle]);

        game_state->vaos.data[EntityIdHero] = MeshVAOArray[Circle];
        game_state->scales.data[EntityIdHero] = (vec3s){1.f, 1.f, 1.f};
        shaderCreate(&game_state->shaderPrograms.data[EntityIdHero], "resources/dbg.vert", "resources/dbg.frag");
        // shaderCreate(&game_state->shaderPrograms.data[EntityIdHero], "resources/simple.vert", "resources/simple.frag");
        textureCreate(&game_state->textures.data[EntityIdStatic], "resources/white.jpg");
        // textureCreate(&game_state->textures.data[EntityIdHero], "resources/lowres.jpg");

        game_state->vaos.data[EntityIdStatic] = MeshVAOArray[Circle];
        game_state->positions.data[EntityIdStatic] = (vec3s){0.f, 4.f, 0.f};
        game_state->scales.data[EntityIdStatic] = (vec3s){2.f, 2.f, 2.f};
        shaderCreate(&game_state->shaderPrograms.data[EntityIdStatic], "resources/dbg.vert", "resources/dbg.frag");
        // shaderCreate(&game_state->shaderPrograms.data[EntityIdStatic], "resources/simple.vert", "resources/simple.frag");
        textureCreate(&game_state->textures.data[EntityIdStatic], "resources/white.jpg");
        // textureCreate(&game_state->textures.data[EntityIdStatic], "resources/lowres.jpg");

        // shaderCreate(&game_state->shaderPrograms.data[EntityIdHero], "resources/simple.vert", "resources/simple.frag");
        // textureCreate(&game_state->textures.data[EntityIdHero], "resources/container.jpg");
        // textureCreate(&game_state->textures.data[EntityIdHero], "resources/lowres.jpg");

        for (int i = 0; i < TotalEntityCount; ++i) {
            game_state->models.data[i] = glms_mat4_identity();
        }

        // MVP
        game_state->view = glms_mat4_identity();
        game_state->view = glms_translate(game_state->view, (vec3s){0.f, 0.f, -15.f});
        // game_state->view = glms_rotate(game_state->view, glm_rad(-90.f), (vec3s){1.f, 0.f, 0.f});
        game_state->view = glms_rotate(game_state->view, glm_rad(-45.f), (vec3s){1.f, 0.f, 0.f});
        // game_state->view = glms_rotate(game_state->view, glm_rad(0.f), (vec3s){1.f, 0.f, 0.f});
        game_state->view = glms_scale(game_state->view, (vec3s){1.f, 1.f, 1.f});

        game_state->proj = glms_mat4_identity();
        game_state->proj = glms_perspective(glm_rad(45.f), 800.f / 600.f, 0.1f, 100.f);
        // game_state->model = glms_rotate(game_state->model, glm_rad(90.f), (vec3s){0.f, 0.f, 1.f});
        // game_state->model = glms_scale(game_state->model, (vec3s){.5f, .5f, .5f});
    }

    //input
    //--------------------------------------------------------------------------------------------------- 
    // GameControllerInput *input0 = &input->Controllers[0];
    for (i32 controller_index = 0; controller_index < sizeofarray(input->Controllers); ++controller_index) {
        if (input->Controllers[controller_index].IsAnalogue) {
            game_state->positions.data[EntityIdHero].x += input->Controllers[controller_index].StickAverage.x * .1f;
            game_state->positions.data[EntityIdHero].y += input->Controllers[controller_index].StickAverage.y * .1f;
        } else {
        }
        if(input->Controllers[controller_index].Left.EndedDown) {
            // printf("on\n");
            game_state->positions.data[EntityIdHero].x -= 0.01f;
        } 
        if (input->Controllers[controller_index].Right.EndedDown) {
            game_state->positions.data[EntityIdHero].x += 0.01f;
        } 
        if (input->Controllers[controller_index].Up.EndedDown) {
            game_state->positions.data[EntityIdHero].y += 0.01f;
        }
        if (input->Controllers[controller_index].Down.EndedDown) {
            game_state->positions.data[EntityIdHero].y -= 0.01f;
        } 
    }
    // rot += 0.1f;
    // vec3s a = (vec3s){input->Controllers[0].StickAverage.x, 0.f, 0.f};
    // vec3s b = (vec3s){0.f, input->Controllers[0].StickAverage.y, 0.f};
    vec3s a = (vec3s){ input->Controllers[1].StickAverage.x, input->Controllers[1].StickAverage.y, 0.f };
    a = glms_vec3_normalize(a);
    // printf("a = {%f, %f, %f}\n", a.x, a.y, a.z);
    // vec2s a = input->Controllers[1].StickAverage;
    // printf("%f, %f\n", a.x, a.y);
    vec3s b = (vec3s){ 0.f, 1.f, 0.f };
    if (glms_vec3_norm(a) != 0) {
        game_state->angles.data[EntityIdHero] = glms_vec3_angle(a, b);
        if (a.x < 0) {
            b = glms_vec3_scale(b, -1.f);
            game_state->angles.data[EntityIdHero] = glms_vec3_angle(a, b);
            game_state->angles.data[EntityIdHero] += Pi;
        }
    }
    // printf("radians = %f\n", game_state->angles.data[EntityIdHero]);
    // printf("angle = %f\n", glm_deg(game_state->angles.data[EntityIdHero]));
    // printf("norm = %f\n", glms_vec3_norm(a));
    // printf("dot = %f\n", glms_vec3_dot(a, b));

    //update
    //--------------------------------------------------------------------------------------------------- 
    // glUniform3f(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdHero], "inputPos"), game_state->positions.data[EntityIdHero].x, game_state->positions.data[EntityIdHero].y, game_state->positions.data[EntityIdHero].z);
    // glUniform3f(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdHero], "inputPos"), ((f32)input->MousePos.x / (1024.f / 4.f)) - 2.f, (((f32)input->MousePos.y / (576.f / 4.f)) * -1.f) + 2.f, 0.f);

    // hero
    game_state->models.data[EntityIdHero] = glms_mat4_identity();
    // game_state->models.data[EntityIdHero] = glms_translate(game_state->models.data[EntityIdHero], (vec3s){0.f, 0.f, 0.f});
    game_state->models.data[EntityIdHero] = glms_translate(game_state->models.data[EntityIdHero], (vec3s){game_state->positions.data[EntityIdHero].x, game_state->positions.data[EntityIdHero].y, 0.f});
    game_state->models.data[EntityIdHero] = glms_rotate(game_state->models.data[EntityIdHero], game_state->angles.data[EntityIdHero], (vec3s){0.f, 0.f, -1.f});
    game_state->models.data[EntityIdHero] = glms_scale(game_state->models.data[EntityIdHero], game_state->scales.data[EntityIdHero]);

    // static
    game_state->models.data[EntityIdStatic] = glms_mat4_identity();
    game_state->models.data[EntityIdStatic] = glms_translate(game_state->models.data[EntityIdStatic], game_state->positions.data[EntityIdStatic]);
    game_state->models.data[EntityIdStatic] = glms_rotate(game_state->models.data[EntityIdStatic], 0.f, (vec3s){0.f, 0.f, -1.f});
    game_state->models.data[EntityIdStatic] = glms_scale(game_state->models.data[EntityIdStatic], game_state->scales.data[EntityIdStatic]);

    f32 r0 = game_state->scales.data[EntityIdHero].x;
    vec3s p0 = game_state->positions.data[EntityIdHero];

    f32 r1 = game_state->scales.data[EntityIdStatic].x;
    vec3s p1 = game_state->positions.data[EntityIdStatic];

    vec3s p0p1 = glms_vec3_sub(p0, p1);
    f32 dist = glms_vec3_norm(p0p1);
    f32 r0r1 = r0 + r1;

    localpersist bool coll = false;
    if (dist < r0r1) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        game_state->positions.data[EntityIdHero] = glms_vec3_add(game_state->positions.data[EntityIdHero], impulse_vec);
        printf("%d, ", coll);
        printf("%f\n", dist);
        printf("\n");
    } else {
        coll = false;
        printf("%d, ", coll);
        printf("%f\n", dist);
        printf("\n");
    }

    // mouse deprojection
    // printf("rot = %f\n", rot);
    // game_state->models.data[EntityIdHero] = glms_translate(game_state->models.data[EntityIdHero], (vec3s){((f32)input->MousePos.x / (1024.f / 4.f)) - 2.f, (((f32)input->MousePos.y / (576.f / 4.f)) * -1.f) + 2.f, 0.f});
    // game_state->models.data[EntityIdHero] = glms_translate(game_state->models.data[EntityIdHero], game_state->positions.data[EntityIdHero]);
    // game_state->models.data[EntityIdHero] = glms_rotate(game_state->models.data[EntityIdHero], glm_rad(rot), (vec3s){1.f, 0.f, 1.f});
    localpersist bool s = true;
    // printf("%d\n", input->MouseButtons[0].EndedDown);
    if (input->MouseButtons[0].EndedDown) { s = false; } else { s = true; }
    // glUniform1f(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdHero], "scl"), s);
    // // glUniform3f(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdHero], "inputPos"), input->MousePos.x, 0.f, 0.f);
    // // glUniform3f(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdHero], "inputPos"), 0.f, 0.f, 0.f);

    //render
    //--------------------------------------------------------------------------------------------------- 
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glBindTexture(GL_TEXTURE_2D, game_state->textures.data[EntityIdHero]);
    glUseProgram(game_state->shaderPrograms.data[EntityIdHero]);
    glUniform4f(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdHero], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdHero], "model"), 1, GL_FALSE, &game_state->models.data[EntityIdHero].m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdHero], "view"), 1, GL_FALSE, &game_state->view.m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdHero], "proj"), 1, GL_FALSE, &game_state->proj.m00);
    glBindVertexArray(game_state->vaos.data[EntityIdHero]);
    glDrawElements(GL_TRIANGLES, sizeofarray(circle_indices), GL_UNSIGNED_INT, 0);

    glBindTexture(GL_TEXTURE_2D, game_state->textures.data[EntityIdStatic]);
    glUseProgram(game_state->shaderPrograms.data[EntityIdStatic]);
    glUniform4f(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdStatic], "Color"), 0.0f, 0.0f, 1.0f, 1.0f);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdStatic], "model"), 1, GL_FALSE, &game_state->models.data[EntityIdStatic].m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdStatic], "view"), 1, GL_FALSE, &game_state->view.m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityIdStatic], "proj"), 1, GL_FALSE, &game_state->proj.m00);
    glBindVertexArray(game_state->vaos.data[EntityIdStatic]);
    glDrawElements(GL_TRIANGLES, sizeofarray(circle_indices), GL_UNSIGNED_INT, 0);

    return;
}
