#version 430 core

// Transforms each vertex from model space to clip space.

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec4 inColor;

struct Light {
    vec4 position;
    vec4 direction;
    vec4 color;
    vec4 coneAngles;
};

layout(std140, binding = 0) uniform FrameConstants {
    mat4 viewProjection;
    vec4 cameraPosition;
    vec4 ambientColor;
    Light lights[8];
};

layout(std140, binding = 1) uniform ObjectConstants {
    mat4 model;
    mat4 normalMatrix;
    vec4 baseColor;
    vec4 surface;
    vec4 textureFlags;
};

out vec3 worldPosition;
out vec3 worldNormal;
out vec2 uv;
out vec4 vertexColor;

void main() {
    vec4 world = model * vec4(inPosition, 1.0);
    worldPosition = world.xyz;
    worldNormal = mat3(normalMatrix) * inNormal;
    uv = inUV * surface.z;
    vertexColor = inColor;
    gl_Position = viewProjection * world;
}
