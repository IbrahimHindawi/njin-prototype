#pragma once
#include <core.h>
#include <glad/glad.h>
#include "njin.h"
#include "shops.h"

// $input
typedef struct guiops_input guiops_input;
struct guiops_input {
    f32 mouse_x;
    f32 mouse_y;
    bool mouse_down;
    bool mouse_pressed;
    bool mouse_released;
    i32 hot_item;
    i32 active_item;
};

inline guiops_input guiops_input_from_njin(njin_input *input) {
    guiops_input out;
    out.mouse_x = (f32)input->MousePos.x;
    out.mouse_y = (f32)input->MousePos.y;
    out.mouse_down = njin_input_down(input->MouseButtons[mouse_left]);
    out.mouse_pressed = njin_input_pressed(input->MouseButtons[mouse_left]);
    out.mouse_released = njin_input_released(input->MouseButtons[mouse_left]);
    return out;
}

// Check whether current mouse position is within a rectangle
i32 guiops_input_region_hit(guiops_input *input, i32 x, i32 y, i32 w, i32 h) {
    if (input->mouse_x < x || input->mouse_y < y || input->mouse_x >= x + w || input->mouse_y >= y + h) {
        return 0;
    }
    return 1;
}

// $rendercore
typedef struct guiops_vtx guiops_vtx;
struct guiops_vtx {
    f32 x, y;
    f32 u, v;
    u32 rgba;
};

typedef struct guiops_ui_gpu guiops_ui_gpu;
struct guiops_ui_gpu {
    u32 vao;
    u32 vbo;
    i32 max_vtx;
};

typedef struct guiops_drawlist guiops_drawlist;
struct guiops_drawlist {
    guiops_vtx *vtx;
    i32 vtx_count;
    i32 vtx_cap;
};

static void guiops_uigpu_initialize(guiops_ui_gpu *ui, i32 max_vtx) {
    ui->max_vtx = max_vtx;

    glGenVertexArrays(1, &ui->vao);
    glBindVertexArray(ui->vao);

    glGenBuffers(1, &ui->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, ui->vbo);

    glBufferData(GL_ARRAY_BUFFER, (size_t)max_vtx * sizeof(guiops_vtx), 0, GL_STREAM_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(guiops_vtx), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(guiops_vtx), (void*)(2 * sizeof(f32)));

    glEnableVertexAttribArray(2);
    glVertexAttribIPointer(2, 1, GL_UNSIGNED_INT, sizeof(guiops_vtx), (void*)(4 * sizeof(f32)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

static void guiops_draw(njin_memory *memory, guiops_ui_gpu *ui, guiops_vtx *vtx, i32 vtx_count, njin_viewport vp, shops_shader shader, u32 tex_white) {
    if (vtx_count <= 0) return;
    if (vtx_count > ui->max_vtx) vtx_count = ui->max_vtx;

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(shader.id);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex_white);
    glUniform1i(shops_shader_uniform_get(&memory->permanent, &shader, "u_tex"), 0);

    glUniform2f(shops_shader_uniform_get(&memory->permanent, &shader, "u_viewport_px"), (f32)vp.width, (f32)vp.height);

    glBindVertexArray(ui->vao);
    glBindBuffer(GL_ARRAY_BUFFER, ui->vbo);

    // Orphan + upload (streaming pattern)
    glBufferData(GL_ARRAY_BUFFER, (size_t)vtx_count * sizeof(guiops_vtx), 0, GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, (size_t)vtx_count * sizeof(guiops_vtx), vtx);

    glDrawArrays(GL_TRIANGLES, 0, vtx_count);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

static u32 guiops_pack_rgba8(f32 r, f32 g, f32 b, f32 a) {
    u32 R = (u32)(r * 255.0f + 0.5f); if (R > 255) R = 255;
    u32 G = (u32)(g * 255.0f + 0.5f); if (G > 255) G = 255;
    u32 B = (u32)(b * 255.0f + 0.5f); if (B > 255) B = 255;
    u32 A = (u32)(a * 255.0f + 0.5f); if (A > 255) A = 255;
    return (R << 0) | (G << 8) | (B << 16) | (A << 24);
}

static void guiops_rect_filled(guiops_drawlist *dl, f32 x, f32 y, f32 w, f32 h, u32 rgba) {
    if (dl->vtx_count + 6 > dl->vtx_cap) return; // or Assert

    f32 x0 = x;
    f32 y0 = y;
    f32 x1 = x + w;
    f32 y1 = y + h;

    guiops_vtx *dst = dl->vtx + dl->vtx_count;

    // tri 1
    dst[0] = (guiops_vtx){x0, y0, 0.0f, 0.0f, rgba};
    dst[1] = (guiops_vtx){x1, y0, 1.0f, 0.0f, rgba};
    dst[2] = (guiops_vtx){x1, y1, 1.0f, 1.0f, rgba};

    // tri 2
    dst[3] = (guiops_vtx){x0, y0, 0.0f, 0.0f, rgba};
    dst[4] = (guiops_vtx){x1, y1, 1.0f, 1.0f, rgba};
    dst[5] = (guiops_vtx){x0, y1, 0.0f, 1.0f, rgba};

    dl->vtx_count += 6;
}

void guiops_begin(guiops_input *input) {
    input->hot_item = 0;
}

void guiops_end(guiops_input *input) {
    if (input->mouse_down == 0) {
        input->active_item = 0;    
    } else {
        if (input->active_item == 0) {
            input->active_item  = 0;
        }
    }
}

static bool guiops_button(guiops_input *input, guiops_drawlist *draw_list, i32 id, i32 x, i32 y, i32 w, i32 h, u32 color) {
    if (guiops_input_region_hit(input, x, y, w, h)) {
        input->hot_item = id;
        if (input->active_item == 0 && input->mouse_down) {
            input->active_item = id;
        }
    }
    // shadow?
    guiops_rect_filled(draw_list, x+8, y+8, w, h, guiops_pack_rgba8(0.f, 0.f, 0.f, 1.f));
    if (input->hot_item == id) {
        if (input->active_item == id) {
            // hot & active
            guiops_rect_filled(draw_list, x+2, y+2, w, h, guiops_pack_rgba8(.6f, .6f, .6f, 1.f));
        } else {
            // hot
            guiops_rect_filled(draw_list, x, y, w, h, guiops_pack_rgba8(.3f, .3f, .6f, 1.f));
        }
    } else {
        // normal
        guiops_rect_filled(draw_list, x, y, w, h, color);
    }
    if (input->mouse_down == 0 && input->hot_item == id && input->active_item == id) {
        return true;
    }
    return false;
}
