#include "njin.h"
#include "win32_njin.h"
#include <glad/gl.h>

#include "models/circle.h"
#include "models/box.h"

#define TotalEntityCount 32
#define EntityHero 0
#define EntityStatic 1
#define EntityStatic2 2
#define EntityStatic3 3
#define EntityStatic4 4

// sops
//---------------------------------------------------------------------------------------------------
enum MeshName {
    Circle,
    Box,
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

// physics
enum Shape {
    ShapeCircle,
    ShapeBox,
    ShapeCount
};

void collide_circles(GameState *game_state, i32 entity_a, i32 entity_b) {
    // collisions
    f32 r0 = game_state->scales.data[entity_a].x;
    vec3s p0 = game_state->positions.data[entity_a];

    f32 r1 = game_state->scales.data[entity_b].x;
    vec3s p1 = game_state->positions.data[entity_b];

    vec3s p0p1 = glms_vec3_sub(p0, p1);
    f32 dist = glms_vec3_norm(p0p1);
    f32 r0r1 = r0 + r1;

    localpersist bool coll = false;
    if (dist < r0r1 && dist != 0.f) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // game_state->positions.data[entity_a] = glms_vec3_add(game_state->positions.data[entity_a], impulse_vec);
        game_state->velocities.data[entity_a] = glms_vec3_add(game_state->velocities.data[entity_a], impulse_vec);

        impulse_vec = glms_vec3_scale(impulse_vec, -1.f);
        game_state->velocities.data[entity_b] = glms_vec3_add(game_state->velocities.data[entity_b], impulse_vec);
        printf("%d, %f\n", coll, dist);
    } else {
        coll = false;
        printf("%d, %f\n", coll, dist);
    }
}

void collide_circles_single(GameState *game_state, i32 entity_a, i32 entity_b) {
    // collisions
    f32 r0 = game_state->scales.data[entity_a].x;
    vec3s p0 = game_state->positions.data[entity_a];

    f32 r1 = game_state->scales.data[entity_b].x;
    vec3s p1 = game_state->positions.data[entity_b];

    vec3s p0p1 = glms_vec3_sub(p0, p1);
    f32 dist = glms_vec3_norm(p0p1);
    f32 r0r1 = r0 + r1;

    localpersist bool coll = false;
    if (dist < r0r1 && dist != 0.f && entity_a != entity_b) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // game_state->positions.data[entity_a] = glms_vec3_add(game_state->positions.data[entity_a], impulse_vec);
        game_state->velocities.data[entity_a] = glms_vec3_add(game_state->velocities.data[entity_a], impulse_vec);

        // impulse_vec = glms_vec3_scale(impulse_vec, -1.f);
        // game_state->velocities.data[entity_b] = glms_vec3_add(game_state->velocities.data[entity_b], impulse_vec);
        // printf("%d, %f\n", coll, dist);
    } else {
        coll = false;
        // printf("%d, %f\n", coll, dist);
    }
}

void collide_boxes_single(GameState *game_state, i32 entity_a, i32 entity_b) {
    // AABB
}

// a = circle, b = box
void collide_circles_boxes_single(GameState *game_state, i32 entity_a, i32 entity_b) {
    // printf("CB\n");
    f32 cx = game_state->positions.data[entity_a].x;
    f32 cy = game_state->positions.data[entity_a].y;
    f32 testx = cx;
    f32 testy = cy;
    f32 rx = game_state->positions.data[entity_b].x - game_state->scales.data[entity_b].x;
    f32 ry = game_state->positions.data[entity_b].y - game_state->scales.data[entity_b].y;
    f32 rw = game_state->scales.data[entity_b].x * 2.f;
    f32 rh = game_state->scales.data[entity_b].y * 2.f;
    if (cx < rx) {
        testx = rx;
    } else if (cx > rx + rw) {
        testx = rx + rw;
    }
    if (cy < ry) {
        testy = ry;
    } else if (cy > ry + rh) {
        testy = ry + rh;
    }
    f32 distx = cx - testx;
    f32 disty = cy - testy;
    f32 dist = sqrt((distx * distx) + (disty * disty));
    // printf("dist = %f\n", dist);
    f32 r0r1 = game_state->scales.data[entity_a].x * .5f + game_state->scales.data[entity_b].x * .5f;
    // printf("r0r1 = %f\n", r0r1);
    localpersist bool bccoll = false;
    if (dist <= game_state->scales.data[entity_a].x) {
        bccoll = true;
        f32 impulse = r0r1 - dist;
        // f32 impulse = 1.f - dist;
        vec3s p0p1 = glms_vec3_sub(game_state->positions.data[entity_a], game_state->positions.data[entity_b]);
        vec3s np0p1 = glms_vec3_normalize(p0p1);
        vec3s impulse_vec = glms_vec3_scale(np0p1, impulse);
        game_state->velocities.data[entity_a] = glms_vec3_add(game_state->velocities.data[entity_a], impulse_vec);
        // printf("bccoll = %d\n", bccoll);
    } else {
        bccoll = false;
        // printf("bccoll = %d\n", bccoll);
    }
}

void collide(GameState *game_state, i32 entity_a, i32 entity_b) {
    u32 shape_a = game_state->shapes.data[entity_a];
    u32 shape_b = game_state->shapes.data[entity_b];
    if (shape_a == ShapeCircle && shape_b == ShapeCircle) {
        collide_circles_single(game_state, entity_a, entity_b);
    } else if (shape_a == ShapeBox && shape_b == ShapeBox) {
        collide_boxes_single(game_state, entity_a, entity_b);
    } else if (shape_a == ShapeCircle && shape_b == ShapeBox) {
        collide_circles_boxes_single(game_state, entity_a, entity_b);
    } else if (shape_a == ShapeBox && shape_b == ShapeCircle) {
        collide_circles_boxes_single(game_state, entity_b, entity_a);
    }
}

// game
//---------------------------------------------------------------------------------------------------
void gameUpdateAndRender(GameMemory *memory, GameClocks game_clocks, GameInput *input) {
    // memory is zero
    // init
    GameState *game_state = memory->PermanentStorage;
    if (!memory->Initialized) {
        memory->Initialized = true;

        // alloc
        game_state->models = hkArray_mat4s_create(TotalEntityCount);
        game_state->positions = hkArray_vec3s_create(TotalEntityCount); 
        game_state->velocities = hkArray_vec3s_create(TotalEntityCount); 
        game_state->rotations = hkArray_vec3s_create(TotalEntityCount); 
        game_state->scales = hkArray_vec3s_create(TotalEntityCount); 
        game_state->angles = hkArray_f32_create(TotalEntityCount);   
        game_state->speeds = hkArray_f32_create(TotalEntityCount);   
        game_state->vaos = hkArray_u32_create(TotalEntityCount);  
        game_state->shaderPrograms = hkArray_u32_create(TotalEntityCount);
        game_state->textures = hkArray_u32_create(TotalEntityCount);   
        game_state->shapes = hkArray_u32_create(TotalEntityCount);   

        MeshRawDataArray[Circle] = MeshDataInitialize(circle_vertices, sizeofarray(circle_vertices), circle_indices, sizeofarray(circle_indices));
        MeshVAOGen(&MeshVAOArray[Circle], &MeshRawDataArray[Circle]);

        MeshRawDataArray[Box] = MeshDataInitialize(box_vertices, sizeofarray(box_vertices), box_indices, sizeofarray(box_indices));
        MeshVAOGen(&MeshVAOArray[Box], &MeshRawDataArray[Box]);

        // hero
        game_state->vaos.data[EntityHero] = MeshVAOArray[Circle];
        game_state->positions.data[EntityStatic] = (vec3s){0.f, 0.f, 0.f};
        game_state->scales.data[EntityHero] = (vec3s){1.f, 1.f, 1.f};
        game_state->speeds.data[EntityHero] = 1.f;
        game_state->shapes.data[EntityHero] = ShapeCircle;
        shaderCreate(&game_state->shaderPrograms.data[EntityHero], "resources/dbg.vert", "resources/dbg.frag");
        textureCreate(&game_state->textures.data[EntityHero], "resources/white.jpg");
        // shaderCreate(&game_state->shaderPrograms.data[EntityHero], "resources/simple.vert", "resources/simple.frag");
        // textureCreate(&game_state->textures.data[EntityHero], "resources/lowres.jpg");

        // object
        game_state->vaos.data[EntityStatic] = MeshVAOArray[Circle];
        game_state->positions.data[EntityStatic] = (vec3s){0.f, 4.f, 0.f};
        game_state->scales.data[EntityStatic] = (vec3s){2.f, 2.f, 2.f};
        game_state->speeds.data[EntityStatic] = .0f;
        game_state->shapes.data[EntityStatic] = ShapeCircle;
        shaderCreate(&game_state->shaderPrograms.data[EntityStatic], "resources/dbg.vert", "resources/dbg.frag");
        textureCreate(&game_state->textures.data[EntityStatic], "resources/white.jpg");
        // shaderCreate(&game_state->shaderPrograms.data[EntityStatic], "resources/simple.vert", "resources/simple.frag");
        // textureCreate(&game_state->textures.data[EntityStatic], "resources/lowres.jpg");

        // object
        game_state->vaos.data[EntityStatic2] = MeshVAOArray[Circle];
        game_state->positions.data[EntityStatic2] = (vec3s){0.f, -4.f, 0.f};
        game_state->scales.data[EntityStatic2] = (vec3s){2.f, 2.f, 2.f};
        game_state->speeds.data[EntityStatic2] = .1f;
        game_state->shapes.data[EntityHero] = ShapeCircle;
        shaderCreate(&game_state->shaderPrograms.data[EntityStatic2], "resources/dbg.vert", "resources/dbg.frag");
        textureCreate(&game_state->textures.data[EntityStatic2], "resources/white.jpg");
        // shaderCreate(&game_state->shaderPrograms.data[EntityStatic2], "resources/simple.vert", "resources/simple.frag");
        // textureCreate(&game_state->textures.data[EntityStatic2], "resources/lowres.jpg");

        // object
        game_state->vaos.data[EntityStatic3] = MeshVAOArray[Box];
        game_state->positions.data[EntityStatic3] = (vec3s){4.f, 0.f, 0.f};
        game_state->scales.data[EntityStatic3] = (vec3s){1.f, 1.f, 1.f};
        game_state->speeds.data[EntityStatic3] = .0f;
        game_state->shapes.data[EntityStatic3] = ShapeBox;
        shaderCreate(&game_state->shaderPrograms.data[EntityStatic3], "resources/dbg.vert", "resources/dbg.frag");
        textureCreate(&game_state->textures.data[EntityStatic3], "resources/white.jpg");
        // shaderCreate(&game_state->shaderPrograms.data[EntityStatic3], "resources/simple.vert", "resources/simple.frag");
        // textureCreate(&game_state->textures.data[EntityStatic3], "resources/lowres.jpg");

        // object
        game_state->vaos.data[EntityStatic4] = MeshVAOArray[Box];
        game_state->positions.data[EntityStatic4] = (vec3s){4.f, 2.f, 0.f};
        game_state->scales.data[EntityStatic4] = (vec3s){1.f, 1.f, 1.f};
        game_state->speeds.data[EntityStatic4] = .0f;
        game_state->shapes.data[EntityStatic4] = ShapeBox;
        shaderCreate(&game_state->shaderPrograms.data[EntityStatic4], "resources/dbg.vert", "resources/dbg.frag");
        textureCreate(&game_state->textures.data[EntityStatic4], "resources/white.jpg");

        // shaderCreate(&game_state->shaderPrograms.data[EntityHero], "resources/simple.vert", "resources/simple.frag");
        // textureCreate(&game_state->textures.data[EntityHero], "resources/container.jpg");
        // textureCreate(&game_state->textures.data[EntityHero], "resources/lowres.jpg");

        for (int i = 0; i < TotalEntityCount; ++i) {
            game_state->models.data[i] = glms_mat4_identity();
        }

        // MVP
        game_state->view = glms_mat4_identity();
        game_state->view = glms_translate(game_state->view, (vec3s){0.f, 0.f, -15.f});
        // game_state->view = glms_rotate(game_state->view, glm_rad(-90.f), (vec3s){1.f, 0.f, 0.f});
        // game_state->view = glms_rotate(game_state->view, glm_rad(-45.f), (vec3s){1.f, 0.f, 0.f});
        game_state->view = glms_rotate(game_state->view, glm_rad(0.f), (vec3s){1.f, 0.f, 0.f});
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
        const f32 speed = .01f;
        if (input->Controllers[controller_index].IsAnalogue) {
            game_state->velocities.data[EntityHero].x = input->Controllers[controller_index].StickAverage.x * speed;
            game_state->velocities.data[EntityHero].y = input->Controllers[controller_index].StickAverage.y * speed;
        }
        // game_state->velocities.data[EntityHero].x = -speed * (f32)(input->Controllers[0].Left.EndedDown);
        // game_state->velocities.data[EntityHero].x = speed * (f32)(input->Controllers[0].Right.EndedDown);
        // game_state->velocities.data[EntityHero].y = -speed * (f32)(input->Controllers[0].Down.EndedDown);
        // game_state->velocities.data[EntityHero].y = speed * (f32)(input->Controllers[0].Up.EndedDown);
        // run only on index zero (which is keyboard)
        game_state->velocities.data[EntityHero].x = 0.f;
        game_state->velocities.data[EntityHero].y = 0.f;
        if (input->Controllers[0].Left.EndedDown) {
            game_state->velocities.data[EntityHero].x = -speed;
        }
        if (input->Controllers[0].Right.EndedDown) {
            game_state->velocities.data[EntityHero].x = speed;
        }
        if (input->Controllers[0].Up.EndedDown) {
            game_state->velocities.data[EntityHero].y = speed;
        }
        if (input->Controllers[0].Down.EndedDown) {
            game_state->velocities.data[EntityHero].y = -speed;
        }
    }
    // rot += 0.1f;
    // vec3s a = (vec3s){input->Controllers[0].StickAverage.x, 0.f, 0.f};
    // vec3s b = (vec3s){0.f, input->Controllers[0].StickAverage.y, 0.f};
    // vec3s a = (vec3s){ input->Controllers[1].StickAverage.x, input->Controllers[1].StickAverage.y, 0.f };
    vec3s a = (vec3s){ game_state->velocities.data[EntityHero].x, game_state->velocities.data[EntityHero].y, 0.f };
    a = glms_vec3_normalize(a);
    // printf("a = {%f, %f, %f}\n", a.x, a.y, a.z);
    // vec2s a = input->Controllers[1].StickAverage;
    // printf("%f, %f\n", a.x, a.y);
    vec3s b = (vec3s){ 0.f, 1.f, 0.f };
    if (glms_vec3_norm(a) != 0) {
        game_state->angles.data[EntityHero] = glms_vec3_angle(a, b);
        if (a.x < 0) {
            b = glms_vec3_scale(b, -1.f);
            game_state->angles.data[EntityHero] = glms_vec3_angle(a, b);
            game_state->angles.data[EntityHero] += Pi;
        }
    }
    // printf("radians = %f\n", game_state->angles.data[EntityHero]);
    // printf("angle = %f\n", glm_deg(game_state->angles.data[EntityHero]));
    // printf("norm = %f\n", glms_vec3_norm(a));
    // printf("dot = %f\n", glms_vec3_dot(a, b));

    //update
    //--------------------------------------------------------------------------------------------------- 
    // glUniform3f(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "inputPos"), game_state->positions.data[EntityHero].x, game_state->positions.data[EntityHero].y, game_state->positions.data[EntityHero].z);
    // glUniform3f(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "inputPos"), ((f32)input->MousePos.x / (1024.f / 4.f)) - 2.f, (((f32)input->MousePos.y / (576.f / 4.f)) * -1.f) + 2.f, 0.f);

    // hero
    game_state->models.data[EntityHero] = glms_mat4_identity();
    // game_state->models.data[EntityHero] = glms_translate(game_state->models.data[EntityHero], (vec3s){0.f, 0.f, 0.f});
    game_state->models.data[EntityHero] = glms_translate(game_state->models.data[EntityHero], (vec3s){game_state->positions.data[EntityHero].x, game_state->positions.data[EntityHero].y, 0.f});
    game_state->models.data[EntityHero] = glms_rotate(game_state->models.data[EntityHero], game_state->angles.data[EntityHero], (vec3s){0.f, 0.f, -1.f});
    game_state->models.data[EntityHero] = glms_scale(game_state->models.data[EntityHero], game_state->scales.data[EntityHero]);

    // static
    game_state->models.data[EntityStatic] = glms_mat4_identity();
    game_state->models.data[EntityStatic] = glms_translate(game_state->models.data[EntityStatic], game_state->positions.data[EntityStatic]);
    game_state->models.data[EntityStatic] = glms_rotate(game_state->models.data[EntityStatic], 0.f, (vec3s){0.f, 0.f, -1.f});
    game_state->models.data[EntityStatic] = glms_scale(game_state->models.data[EntityStatic], game_state->scales.data[EntityStatic]);
    // static
    game_state->models.data[EntityStatic2] = glms_mat4_identity();
    game_state->models.data[EntityStatic2] = glms_translate(game_state->models.data[EntityStatic2], game_state->positions.data[EntityStatic2]);
    game_state->models.data[EntityStatic2] = glms_rotate(game_state->models.data[EntityStatic2], 0.f, (vec3s){0.f, 0.f, -1.f});
    game_state->models.data[EntityStatic2] = glms_scale(game_state->models.data[EntityStatic2], game_state->scales.data[EntityStatic2]);
    // static
    game_state->models.data[EntityStatic3] = glms_mat4_identity();
    game_state->models.data[EntityStatic3] = glms_translate(game_state->models.data[EntityStatic3], game_state->positions.data[EntityStatic3]);
    game_state->models.data[EntityStatic3] = glms_rotate(game_state->models.data[EntityStatic3], 0.f, (vec3s){0.f, 0.f, -1.f});
    game_state->models.data[EntityStatic3] = glms_scale(game_state->models.data[EntityStatic3], game_state->scales.data[EntityStatic3]);
    // static
    game_state->models.data[EntityStatic4] = glms_mat4_identity();
    game_state->models.data[EntityStatic4] = glms_translate(game_state->models.data[EntityStatic4], game_state->positions.data[EntityStatic4]);
    game_state->models.data[EntityStatic4] = glms_rotate(game_state->models.data[EntityStatic4], 0.f, (vec3s){0.f, 0.f, -1.f});
    game_state->models.data[EntityStatic4] = glms_scale(game_state->models.data[EntityStatic4], game_state->scales.data[EntityStatic4]);

    // collisions
    // collide_circles(game_state, EntityHero, EntityStatic);
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            // collide_circles_single(game_state, i, j);
            collide(game_state, i, j);
        }
    }
    // collide_circles(game_state, EntityStatic, EntityHero);
    // collide_circles(game_state, EntityStatic2, EntityHero);
    // printf("{%f, %f, %f}\n", game_state->positions.data[EntityHero].x, game_state->positions.data[EntityHero].y, game_state->positions.data[EntityHero].z);

    // integration
    for (int i = 0; i < TotalEntityCount; ++i) {
        game_state->velocities.data[i] = glms_vec3_scale(game_state->velocities.data[i], game_state->speeds.data[i]);
        game_state->positions.data[i] = glms_vec3_add(game_state->positions.data[i], game_state->velocities.data[i]);
    }

    // mouse deprojection
    // printf("rot = %f\n", rot);
    // game_state->models.data[EntityHero] = glms_translate(game_state->models.data[EntityHero], (vec3s){((f32)input->MousePos.x / (1024.f / 4.f)) - 2.f, (((f32)input->MousePos.y / (576.f / 4.f)) * -1.f) + 2.f, 0.f});
    // game_state->models.data[EntityHero] = glms_translate(game_state->models.data[EntityHero], game_state->positions.data[EntityHero]);
    // game_state->models.data[EntityHero] = glms_rotate(game_state->models.data[EntityHero], glm_rad(rot), (vec3s){1.f, 0.f, 1.f});
    localpersist bool s = true;
    // printf("%d\n", input->MouseButtons[0].EndedDown);
    if (input->MouseButtons[0].EndedDown) { s = false; } else { s = true; }
    // glUniform1f(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "scl"), s);
    // // glUniform3f(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "inputPos"), input->MousePos.x, 0.f, 0.f);
    // // glUniform3f(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "inputPos"), 0.f, 0.f, 0.f);

    //render
    //--------------------------------------------------------------------------------------------------- 
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glBindTexture(GL_TEXTURE_2D, game_state->textures.data[EntityHero]);
    glUseProgram(game_state->shaderPrograms.data[EntityHero]);
    glUniform4f(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "Color"), 0.0f, 1.0f, 0.0f, 1.0f);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "model"), 1, GL_FALSE, &game_state->models.data[EntityHero].m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "view"), 1, GL_FALSE, &game_state->view.m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityHero], "proj"), 1, GL_FALSE, &game_state->proj.m00);
    glBindVertexArray(game_state->vaos.data[EntityHero]);
    glDrawElements(GL_TRIANGLES, sizeofarray(circle_indices), GL_UNSIGNED_INT, 0);

    glBindTexture(GL_TEXTURE_2D, game_state->textures.data[EntityStatic]);
    glUseProgram(game_state->shaderPrograms.data[EntityStatic]);
    glUniform4f(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic], "Color"), 0.0f, 0.0f, 1.0f, 1.0f);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic], "model"), 1, GL_FALSE, &game_state->models.data[EntityStatic].m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic], "view"), 1, GL_FALSE, &game_state->view.m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic], "proj"), 1, GL_FALSE, &game_state->proj.m00);
    glBindVertexArray(game_state->vaos.data[EntityStatic]);
    glDrawElements(GL_TRIANGLES, sizeofarray(circle_indices), GL_UNSIGNED_INT, 0);

    glBindTexture(GL_TEXTURE_2D, game_state->textures.data[EntityStatic2]);
    glUseProgram(game_state->shaderPrograms.data[EntityStatic2]);
    glUniform4f(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic2], "Color"), 0.0f, 0.0f, 1.0f, 1.0f);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic2], "model"), 1, GL_FALSE, &game_state->models.data[EntityStatic2].m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic2], "view"), 1, GL_FALSE, &game_state->view.m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic2], "proj"), 1, GL_FALSE, &game_state->proj.m00);
    glBindVertexArray(game_state->vaos.data[EntityStatic2]);
    glDrawElements(GL_TRIANGLES, sizeofarray(circle_indices), GL_UNSIGNED_INT, 0);

    glBindTexture(GL_TEXTURE_2D, game_state->textures.data[EntityStatic3]);
    glUseProgram(game_state->shaderPrograms.data[EntityStatic3]);
    glUniform4f(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic3], "Color"), 0.0f, 0.0f, 1.0f, 1.0f);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic3], "model"), 1, GL_FALSE, &game_state->models.data[EntityStatic3].m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic3], "view"), 1, GL_FALSE, &game_state->view.m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic3], "proj"), 1, GL_FALSE, &game_state->proj.m00);
    glBindVertexArray(game_state->vaos.data[EntityStatic3]);
    glDrawElements(GL_TRIANGLES, sizeofarray(circle_indices), GL_UNSIGNED_INT, 0);

    glBindTexture(GL_TEXTURE_2D, game_state->textures.data[EntityStatic4]);
    glUseProgram(game_state->shaderPrograms.data[EntityStatic4]);
    glUniform4f(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic4], "Color"), 0.0f, 0.0f, 1.0f, 1.0f);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic4], "model"), 1, GL_FALSE, &game_state->models.data[EntityStatic4].m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic4], "view"), 1, GL_FALSE, &game_state->view.m00);
    glUniformMatrix4fv(glGetUniformLocation(game_state->shaderPrograms.data[EntityStatic4], "proj"), 1, GL_FALSE, &game_state->proj.m00);
    glBindVertexArray(game_state->vaos.data[EntityStatic4]);
    glDrawElements(GL_TRIANGLES, sizeofarray(circle_indices), GL_UNSIGNED_INT, 0);

    return;
}
