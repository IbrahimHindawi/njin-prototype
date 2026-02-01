#version 430 core
layout(location=0) in vec2 a_pos_px;
layout(location=1) in vec2 a_uv;
layout(location=2) in uint a_rgba;

uniform vec2 u_viewport_px;

out vec2 v_uv;
out vec4 v_col;

vec4 unpack_rgba8(uint c) {
    float r = float((c >> 0) & 255u) / 255.0;
    float g = float((c >> 8) & 255u) / 255.0;
    float b = float((c >> 16) & 255u) / 255.0;
    float a = float((c >> 24) & 255u) / 255.0;
    return vec4(r,g,b,a);
}

void main() {
    vec2 ndc;
    ndc.x = (a_pos_px.x / u_viewport_px.x) * 2.0 - 1.0;
    ndc.y = 1.0 - (a_pos_px.y / u_viewport_px.y) * 2.0;

    gl_Position = vec4(ndc, 0.0, 1.0);
    v_uv = a_uv;
    v_uv.y = 1.0 - v_uv.y;
    v_col = unpack_rgba8(a_rgba);
}
