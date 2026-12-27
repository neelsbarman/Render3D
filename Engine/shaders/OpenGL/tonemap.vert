#version 430 core

// Full-screen triangle. The positions are already in clip space.

layout(location = 0) in vec3 inPosition;

out vec2 uv;

void main() {
    uv = inPosition.xy * 0.5 + 0.5;
    gl_Position = vec4(inPosition, 1.0);
}
