#version 430 core

layout(location = 0) in vec3 inPosition;
layout(location = 3) in vec4 inColor;

out vec4 vertexColor;

void main() {
    vertexColor = inColor;
    gl_Position = vec4(inPosition, 1.0);
}
