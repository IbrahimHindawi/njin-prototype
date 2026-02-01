#version 430 core
in vec2 v_uv;
in vec4 v_col;
uniform sampler2D u_tex;
out vec4 out_col;

#include "gamma.glsl"

void main() {
    vec4 color = texture(u_tex, v_uv) * v_col;
    out_col = finalize_image(color.rgb, color.a);
}
