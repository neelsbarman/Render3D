#version 430 core

in vec4 vertexColor;

layout(location = 0) out vec4 outColor;

void main() {
    outColor = vertexColor;
}
