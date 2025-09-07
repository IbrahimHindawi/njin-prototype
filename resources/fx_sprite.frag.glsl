#version 430 core

out vec4 FragColor;
in vec3 Coord;

uniform sampler2D uTexture;
uniform vec4 Color;
uniform int uFrameIndex;

const int framesPerRow = 8;
const int framesPerColumn = 8;

const vec2 uv_frame_size = vec2(1.0 / float(framesPerRow), 1.0 / float(framesPerColumn));

vec2 getFrameUVOffset() {
    int frameX = uFrameIndex % framesPerRow;
    int frameY = uFrameIndex / framesPerRow;
    
    // Flip Y if needed (OpenGL usually has bottom-left as (0,0))
    frameY = (framesPerColumn - 1) - frameY;

    return vec2(frameX, frameY) * uv_frame_size;
}

void main(void){
    vec2 uv_offset = getFrameUVOffset();
    vec2 uv_final = vec2(Coord) * uv_frame_size + uv_offset;
    vec4 tex_color = texture(uTexture, uv_final);
    if (tex_color.a < 0.8) {
        discard;
    }
    FragColor = tex_color;
}
