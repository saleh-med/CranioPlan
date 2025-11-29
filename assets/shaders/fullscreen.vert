#version 450
layout(location = 0) in vec2 inPos;
out vec2 uv;
void main() {
    uv = (inPos + 1.0) * 0.5; // map [-1,1] → [0,1]
    gl_Position = vec4(inPos, 0.0, 1.0);
}