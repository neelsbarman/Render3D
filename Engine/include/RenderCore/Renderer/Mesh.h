#pragma once

#include "RenderCore/Renderer/Buffer.h"

#include <memory>
#include <vector>

namespace RenderCore {

// Geometry in CPU memory.
struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

// Used for frustum culling.
struct BoundingSphere {
    glm::vec3 center{0.0f};
    float radius = 0.0f;
};

BoundingSphere CalculateBoundingSphere(const std::vector<Vertex>& vertices);

// Geometry in GPU memory.
struct Mesh {
    std::shared_ptr<VertexBuffer> vertexBuffer;
    std::shared_ptr<IndexBuffer> indexBuffer;
    BoundingSphere bounds;
};

} // namespace RenderCore
