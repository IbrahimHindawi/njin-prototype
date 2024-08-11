#include "njin.h"
#include "win32_njin.h"
#include <glad/gl.h>

#include "models/circle.h"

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

// game
//---------------------------------------------------------------------------------------------------
void gameUpdateAndRender(GameMemory *memory, GameClocks game_clocks, GameInput *input) {
    GameState *game_state = memory->PermanentStorage;
    // memory is zero
    if (!memory->Initialized) {
        memory->Initialized = true;

        i32 width;
        i32 height;
        i32 nchannels;
        glGenTextures(1, &game_state->tex);
        glBindTexture(GL_TEXTURE_2D, game_state->tex);
        // u8 *data = stbi_load("resources/container.jpg", &width, &height, &nchannels, 0);
        u8 *data = stbi_load("resources/white.jpg", &width, &height, &nchannels, 0);
        if (data) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);
        }
        stbi_image_free(data);

        // shaderCreate(&game_state->shaderProgram, "resources/vert.glsl", "resources/frag.glsl");
        // u32 vbo;
        // // u32 vao;
        // u32 ebo;
        // glGenVertexArrays(1, &game_state->vao);
        // glGenBuffers(1, &vbo);
        // glGenBuffers(1, &ebo);

        // glBindVertexArray(game_state->vao);
        // glBindBuffer(GL_ARRAY_BUFFER, vbo);
        // glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        // glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        // glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

        // // position attribute
        // glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        // glEnableVertexAttribArray(0);
        // // color attribute
        // glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        // glEnableVertexAttribArray(1);
        // // texture coord attribute
        // glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        // glEnableVertexAttribArray(2);

        // glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        // glEnableVertexAttribArray(0); 

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        MeshRawDataArray[Circle] = MeshDataInitialize(circle_vertices, sizeofarray(circle_vertices), circle_indices, sizeofarray(circle_indices));
        MeshVAOGen(&MeshVAOArray[Circle], &MeshRawDataArray[Circle]);
        game_state->vao = MeshVAOArray[Circle];
        shaderCreate(&game_state->shaderProgram, "resources/dbg.vert", "resources/dbg.frag");

        game_state->model = glms_mat4_identity();

        game_state->view = glms_mat4_identity();
        game_state->view = glms_translate(game_state->view, (vec3s){0.f, 0.f, -10.f});
        game_state->view = glms_rotate(game_state->view, glm_rad(0.f), (vec3s){1.f, 0.f, 0.f});
        game_state->view = glms_scale(game_state->view, (vec3s){1.f, 1.f, 1.f});

        game_state->proj = glms_mat4_identity();
        game_state->proj = glms_perspective(glm_rad(45.f), 800.f / 600.f, 0.1f, 100.f);
        // game_state->model = glms_rotate(game_state->model, glm_rad(90.f), (vec3s){0.f, 0.f, 1.f});
        // game_state->model = glms_scale(game_state->model, (vec3s){.5f, .5f, .5f});

    }
    //input
    // GameControllerInput *input0 = &input->Controllers[0];
    for (i32 controller_index = 0; controller_index < sizeofarray(input->Controllers); ++controller_index) {
        if (input->Controllers[controller_index].IsAnalogue) {
            game_state->pos.x += input->Controllers[controller_index].StickAverage.x * .1f;
            game_state->pos.y += input->Controllers[controller_index].StickAverage.y * .1f;
        } else {
        }
        if(input->Controllers[controller_index].Left.EndedDown) {
            // printf("on\n");
            game_state->pos.x -= 0.01f;
        } 
        if (input->Controllers[controller_index].Right.EndedDown) {
            game_state->pos.x += 0.01f;
        } 
        if (input->Controllers[controller_index].Up.EndedDown) {
            game_state->pos.y += 0.01f;
        }
        if (input->Controllers[controller_index].Down.EndedDown) {
            game_state->pos.y -= 0.01f;
        } 
    }
    //update
    //render
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // render start
    glBindTexture(GL_TEXTURE_2D, game_state->tex);
    glUseProgram(game_state->shaderProgram);
    // glUniform3f(glGetUniformLocation(game_state->shaderProgram, "inputPos"), game_state->pos.x, game_state->pos.y, game_state->pos.z);
    // glUniform3f(glGetUniformLocation(game_state->shaderProgram, "inputPos"), ((f32)input->MousePos.x / (1024.f / 4.f)) - 2.f, (((f32)input->MousePos.y / (576.f / 4.f)) * -1.f) + 2.f, 0.f);
    glUniform4f(glGetUniformLocation(game_state->shaderProgram, "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderProgram, "model"), 1, GL_FALSE, &game_state->model.m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderProgram, "view"), 1, GL_FALSE, &game_state->view.m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderProgram, "proj"), 1, GL_FALSE, &game_state->proj.m00);
    // rot += 0.1f;
    // vec3s a = (vec3s){input->Controllers[0].StickAverage.x, 0.f, 0.f};
    // vec3s b = (vec3s){0.f, input->Controllers[0].StickAverage.y, 0.f};
    vec3s a = (vec3s){input->Controllers[1].StickAverage.x, -input->Controllers[1].StickAverage.y, 0.f};
    a = glms_vec3_normalize(a);
    printf("a = {%f, %f, %f}\n", a.x, a.y, a.z);
    // vec2s a = input->Controllers[1].StickAverage;
    // printf("%f, %f\n", a.x, a.y);
    vec3s b = (vec3s){0.f, 1.f, 0.f};
    localpersist f32 last_angle = 0;
    game_state->angle = 0; 
    if (glms_vec3_norm(a) != 0) {
        last_angle = glms_vec3_angle(a, b);
        if (a.x < 0) {
            b = glms_vec3_scale(b, -1.f);
            last_angle = glms_vec3_angle(a, b);
            last_angle += Pi;
        }
    }
    // float angle = 0.f;
    // printf("%f\n", game_state->angle);
    printf("angle = %f\n", glm_deg(last_angle));
    printf("norm = %f\n", glms_vec3_norm(a));
    printf("dot = %f\n", glms_vec3_dot(a, b));
    game_state->model = glms_mat4_identity();
    game_state->model = glms_translate(game_state->model, (vec3s){game_state->pos.x, game_state->pos.y, 0.f});
    // game_state->model = glms_translate(game_state->model, (vec3s){0.f, 0.f, 0.f});
    // game_state->model = glms_rotate(game_state->model, 0.f, (vec3s){0.f, 1.f, 0.f});
    game_state->model = glms_rotate(game_state->model, last_angle, (vec3s){0.f, 0.f, 1.f});
    game_state->model = glms_scale(game_state->model, (vec3s){1.f, 1.f, 1.f});
    // printf("rot = %f\n", rot);
    // game_state->model = glms_translate(game_state->model, (vec3s){((f32)input->MousePos.x / (1024.f / 4.f)) - 2.f, (((f32)input->MousePos.y / (576.f / 4.f)) * -1.f) + 2.f, 0.f});
    // game_state->model = glms_translate(game_state->model, game_state->pos);
    // game_state->model = glms_rotate(game_state->model, glm_rad(rot), (vec3s){1.f, 0.f, 1.f});
    localpersist bool s = true;
    // printf("%d\n", input->MouseButtons[0].EndedDown);
    if (input->MouseButtons[0].EndedDown) { s = false; } else { s = true; }
    // glUniform1f(glGetUniformLocation(game_state->shaderProgram, "scl"), s);
    // // glUniform3f(glGetUniformLocation(game_state->shaderProgram, "inputPos"), input->MousePos.x, 0.f, 0.f);
    // // glUniform3f(glGetUniformLocation(game_state->shaderProgram, "inputPos"), 0.f, 0.f, 0.f);
    // glBindVertexArray(game_state->vao);
    // // glDrawArrays(GL_TRIANGLES, 0, 3);
    // glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(game_state->vao);
    glBindTexture(GL_TEXTURE_2D, game_state->tex);
    glDrawElements(GL_TRIANGLES, sizeofarray(circle_indices), GL_UNSIGNED_INT, 0);
    // render end
}
