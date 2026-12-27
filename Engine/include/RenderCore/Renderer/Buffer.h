#pragma once

#include <glm/glm.hpp>

#include <cstdint>

namespace RenderCore {

// Vertex layout shared by every mesh and every shader.
struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 uv{0.0f};
    glm::vec4 color{1.0f};
};

class VertexBuffer {
public:
    virtual ~VertexBuffer() = default;
    virtual uint32_t GetVertexCount() const = 0;
};

class IndexBuffer {
public:
    virtual ~IndexBuffer() = default;
    virtual uint32_t GetIndexCount() const = 0;
};

// ---------------------------------------------------------------------------
// Uniform (constant) buffer contents. The layout has to match the declarations
// in shaders/OpenGL/*.vert|frag and shaders/DirectX/*.hlsl, so only vec4 and
// mat4 are used: those are packed the same way in C++, std140 and HLSL.
// ---------------------------------------------------------------------------

constexpr int kMaxLights = 8;

struct GpuLight {
    glm::vec4 position{0.0f};   // xyz = position, w = light type
    glm::vec4 direction{0.0f};  // xyz = direction, w = range
    glm::vec4 color{0.0f};      // rgb = color * intensity
    glm::vec4 coneAngles{0.0f}; // x = cos(inner angle), y = cos(outer angle)
};

// Updated once per frame.
struct FrameConstants {
    glm::mat4 viewProjection{1.0f};
    glm::vec4 cameraPosition{0.0f};
    glm::vec4 ambientColor{0.0f}; // rgb = ambient color, w = number of lights
    GpuLight lights[kMaxLights];
};

// Updated for every draw call.
struct ObjectConstants {
    glm::mat4 model{1.0f};
    glm::mat4 normalMatrix{1.0f};
    glm::vec4 baseColor{1.0f};
    glm::vec4 surface{0.0f, 0.5f, 1.0f, 0.0f};  // metallic, roughness, uv scale, unlit
    glm::vec4 textureFlags{0.0f};               // has albedo, normal, roughness texture
};

} // namespace RenderCore
