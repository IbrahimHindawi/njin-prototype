#version 430 core
out vec2 UV;

void main() {
    // 3 clip-space vertices that cover the screen
    vec2 pos = vec2(
        (gl_VertexID == 2) ?  3.0 : -1.0,
        (gl_VertexID == 1) ?  3.0 : -1.0
    );
    gl_Position = vec4(pos, 0.0, 1.0);

    // Map from clip-space [-1,1] → UV [0,1]
    UV = (pos * 0.5) + 0.5;
}
