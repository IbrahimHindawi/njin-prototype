#pragma once
#include <core.h>
#include <glad/glad.h>
#include "njin.h"
#include "shops.h"
#include "string8.h"
#include "gui_atlas_meta.h"

#define guiops_null 0

static_internal u32 guiops_fnv1a_32(const void *data, usize size) {
    const u8 *p = (const u8 *)data;
    u32 hash = 2166136261u; // FNV offset basis
    for (usize i = 0; i < size; ++i) {
        hash ^= p[i];
        hash *= 16777619u; // FNV prime
    }
    return hash;
}

// this proc might yield zero in a 1 in 2^32 chance
#define guiops_id(payload) guiops_id_from_string8(string8_immutable(payload))
// #define guiops_id(payload) guiops_fnv1a_32(string8_immutable(payload))
// #define guiops_id(payload) guiops_fnv1a_32(payload, sizeof(payload) - 1)

static_internal u32 guiops_id_from_string8(string8 s) {
    u32 hash = guiops_fnv1a_32(s.data, s.length);
    assert(hash != guiops_null);
    return hash;
}

// $input
typedef enum guiops_key guiops_key;
enum guiops_key {
    guiops_key_confirm,
    guiops_key_cancel,
    guiops_key_up,
    guiops_key_down,
    guiops_key_left,
    guiops_key_right,
    guiops_key_tab_next,
    guiops_key_tab_prev,
    guiops_key_count,
};

typedef struct guiops_input guiops_input;
struct guiops_input {
    i32 hot_item;
    i32 active_item;
    // mouse
    f32 mouse_x;
    f32 mouse_y;
    b32 mouse_down;
    b32 mouse_pressed;
    b32 mouse_released;
    // keyboard
    // i32 kbd_item;
    // i32 key_entered;
    // i32 key_mod;
    // controller
    b32 key_down[guiops_key_count];
    b32 key_pressed[guiops_key_count];
    b32 key_released[guiops_key_count];
    i32 last_widget;
};

static inline void guiops_input_update_from_njin(guiops_input *ui, njin_input *input) {
    ui->mouse_x = (f32)input->MousePos.x;
    ui->mouse_y = (f32)input->MousePos.y;
    ui->mouse_down = njin_input_down(input->MouseButtons[mouse_left]);
    ui->mouse_pressed = njin_input_pressed(input->MouseButtons[mouse_left]);
    ui->mouse_released = njin_input_released(input->MouseButtons[mouse_left]);

    for (i32 k = 0; k < guiops_key_count; ++k) { ui->key_down[k] = 0; ui->key_pressed[k] = 0; ui->key_released[k] = 0; }

    for (i32 i = 0; i < sizeofarray(input->Controllers); ++i) {
        njin_game_controller *c = &input->Controllers[i];
        if (!c->IsConnected) continue;

        ui->key_pressed[guiops_key_confirm] |= njin_input_pressed(c->A);
        ui->key_down[guiops_key_confirm] |= njin_input_down(c->A);
        ui->key_released[guiops_key_confirm] |= njin_input_released(c->A);

        ui->key_pressed[guiops_key_cancel] |= njin_input_pressed(c->B);
        ui->key_down[guiops_key_cancel] |= njin_input_down(c->B);
        ui->key_released[guiops_key_cancel] |= njin_input_released(c->B);

        ui->key_pressed[guiops_key_up] |= njin_input_pressed(c->Up);
        ui->key_down[guiops_key_up] |= njin_input_down(c->Up);

        ui->key_pressed[guiops_key_down] |= njin_input_pressed(c->Down);
        ui->key_down[guiops_key_down] |= njin_input_down(c->Down);

        ui->key_pressed[guiops_key_left] |= njin_input_pressed(c->Left);
        ui->key_down[guiops_key_left] |= njin_input_down(c->Left);

        ui->key_pressed[guiops_key_right] |= njin_input_pressed(c->Right);
        ui->key_down[guiops_key_right] |= njin_input_down(c->Right);
    }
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

// static void guiops_rect_filled(guiops_drawlist *dl, f32 x, f32 y, f32 w, f32 h, u32 rgba) {
//     if (dl->vtx_count + 6 > dl->vtx_cap) return; // or Assert
// 
//     f32 x0 = x;
//     f32 y0 = y;
//     f32 x1 = x + w;
//     f32 y1 = y + h;
// 
//     guiops_vtx *dst = dl->vtx + dl->vtx_count;
// 
//     // tri 1
//     dst[0] = (guiops_vtx){x0, y0, 0.0f, 0.0f, rgba};
//     dst[1] = (guiops_vtx){x1, y0, 1.0f, 0.0f, rgba};
//     dst[2] = (guiops_vtx){x1, y1, 1.0f, 1.0f, rgba};
// 
//     // tri 2
//     dst[3] = (guiops_vtx){x0, y0, 0.0f, 0.0f, rgba};
//     dst[4] = (guiops_vtx){x1, y1, 1.0f, 1.0f, rgba};
//     dst[5] = (guiops_vtx){x0, y1, 0.0f, 1.0f, rgba};
// 
//     dl->vtx_count += 6;
// }

static void guiops_rect_filled(guiops_drawlist *dl, f32 x, f32 y, f32 w, f32 h, u32 rgba) {
    if (dl->vtx_count + 6 > dl->vtx_cap) return; // or Assert

    f32 x0 = x;
    f32 y0 = y;
    f32 x1 = x + w;
    f32 y1 = y + h;

    f32 u0 = guiops_white_uv[0];
    f32 v0 = guiops_white_uv[1];
    f32 u1 = guiops_white_uv[2];
    f32 v1 = guiops_white_uv[3];

    guiops_vtx *dst = dl->vtx + dl->vtx_count;

    dst[0] = (guiops_vtx){x0, y0, u0, v0, rgba};
    dst[1] = (guiops_vtx){x1, y0, u1, v0, rgba};
    dst[2] = (guiops_vtx){x1, y1, u1, v1, rgba};

    dst[3] = (guiops_vtx){x0, y0, u0, v0, rgba};
    dst[4] = (guiops_vtx){x1, y1, u1, v1, rgba};
    dst[5] = (guiops_vtx){x0, y1, u0, v1, rgba};

    dl->vtx_count += 6;
}

void guiops_begin(guiops_input *input) {
    input->hot_item = guiops_null;
}

void guiops_end(guiops_input *input) {
    if (input->mouse_down == 0) {
        input->active_item = guiops_null;    
    } else {
        if (input->active_item == 0) {
            input->active_item  = guiops_null;
        }
    }
}

static b32 guiops_button(guiops_input *input, guiops_drawlist *draw_list, i32 id, i32 x, i32 y, i32 w, i32 h, u32 color) {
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

static i32 guiops_slider(guiops_input *input, guiops_drawlist *draw_list, i32 id, i32 x, i32 y, i32 max, i32 *value) {
    // Calculate mouse cursor's relative y offset
    i32 ypos = ((256 - 16) * *value) / max;

    // Check for hotness
    if (guiops_input_region_hit(input, x+8, y+8, 16, 255)) {
        input->hot_item = id;
        if (input->active_item == 0 && input->mouse_down) {
            input->active_item = id;
        }
    }

    // Render the scrollbar
    guiops_rect_filled(draw_list, x, y, 32, 256+16, guiops_pack_rgba8(0.f, 0.f, 0.f, 1.f));
  
    if (input->active_item == id || input->hot_item == id) {
        guiops_rect_filled(draw_list, x+8, y+8 + ypos, 16, 16, guiops_pack_rgba8(1.f, 1.f, 0.f, 1.f));
    }
    else {
        guiops_rect_filled(draw_list, x+8, y+8 + ypos, 16, 16, guiops_pack_rgba8(0.f, 1.f, 0.f, 1.f));
    }

    // Update widget value
    if (input->active_item == id) {
        i32 mousepos = input->mouse_y - (y + 8);
        if (mousepos < 0) {
            mousepos = 0;
        }
        if (mousepos > 255) {
            mousepos = 255;
        }
        i32 v = (mousepos * max) / 255;
        if (v != *value) {
            *value = v;
            return 1;
        }
    }

    return 0;
}

static void guiops_rect_uv(guiops_drawlist *dl, f32 x, f32 y, f32 w, f32 h, f32 u0, f32 v0, f32 u1, f32 v1, u32 rgba) {
    if (dl->vtx_count + 6 > dl->vtx_cap) return;

    f32 x0 = x;
    f32 y0 = y;
    f32 x1 = x + w;
    f32 y1 = y + h;

    guiops_vtx *dst = dl->vtx + dl->vtx_count;

    dst[0] = (guiops_vtx){x0, y0, u0, v0, rgba};
    dst[1] = (guiops_vtx){x1, y0, u1, v0, rgba};
    dst[2] = (guiops_vtx){x1, y1, u1, v1, rgba};

    dst[3] = (guiops_vtx){x0, y0, u0, v0, rgba};
    dst[4] = (guiops_vtx){x1, y1, u1, v1, rgba};
    dst[5] = (guiops_vtx){x0, y1, u0, v1, rgba};

    dl->vtx_count += 6;
}

static void guiops_text_mono(guiops_drawlist *dl, f32 x, f32 y, u32 rgba, const char *s) {
    f32 px = x;
    f32 py = y;

    f32 cw = (f32)guiops_font_cell_w;
    f32 ch = (f32)guiops_font_cell_h;

    for (; *s; ++s) {
        unsigned char c = (unsigned char)(*s);

        if (c == '\n') {
            px = x;
            py += ch;
            continue;
        }

        guiops_glyph_uv g = guiops_glyph_uv_ascii((u32)c);
        if (g.u0 == 0 && g.v0 == 0 && g.u1 == 0 && g.v1 == 0) {
            px += cw;
            continue;
        }

        guiops_rect_uv(dl, px, py, cw, ch, g.u0, g.v0, g.u1, g.v1, rgba);
        px += cw;
    }
}

static const guiops_atlas_region *guiops_icon_find(u32 id) {
    for (u32 i = 0; i < guiops_icon_count; ++i) {
        if (guiops_icons[i].id == id) return &guiops_icons[i];
    }
    return 0;
}

static void guiops_icon(guiops_drawlist *dl, u32 icon_id, f32 x, f32 y, f32 w, f32 h, u32 rgba) {
    const guiops_atlas_region *r = guiops_icon_find(icon_id);
    if (!r) return;
    guiops_rect_uv(dl, x, y, w, h, r->u0, r->v0, r->u1, r->v1, rgba);
}
