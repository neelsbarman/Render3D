#include "RenderCore/Assets/MeshFactory.h"

#include <glm/gtc/constants.hpp>

#include <algorithm>

namespace RenderCore {

namespace {

// Adds a 1 x 1 square. right x up has to point along the normal so the front side
// is counter-clockwise.
void AddSquare(MeshData& mesh, const glm::vec3& center, const glm::vec3& right, const glm::vec3& up) {
    const auto first = static_cast<uint32_t>(mesh.vertices.size());
    const glm::vec3 normal = glm::cross(right, up);

    const glm::vec2 corners[] = {{-0.5f, -0.5f}, {0.5f, -0.5f}, {0.5f, 0.5f}, {-0.5f, 0.5f}};
    for (const glm::vec2& corner : corners) {
        Vertex vertex;
        vertex.position = center + right * corner.x + up * corner.y;
        vertex.normal = normal;
        vertex.uv = {corner.x + 0.5f, 0.5f - corner.y}; // v = 0 is the top of the image
        mesh.vertices.push_back(vertex);
    }
    for (const uint32_t index : {0u, 1u, 2u, 0u, 2u, 3u}) {
        mesh.indices.push_back(first + index);
    }
}

} // namespace

BoundingSphere CalculateBoundingSphere(const std::vector<Vertex>& vertices) {
    if (vertices.empty()) {
        return {};
    }

    glm::vec3 smallest = vertices.front().position;
    glm::vec3 largest = smallest;
    for (const Vertex& vertex : vertices) {
        smallest = glm::min(smallest, vertex.position);
        largest = glm::max(largest, vertex.position);
    }

    BoundingSphere sphere;
    sphere.center = (smallest + largest) * 0.5f;
    for (const Vertex& vertex : vertices) {
        sphere.radius = std::max(sphere.radius, glm::distance(sphere.center, vertex.position));
    }
    return sphere;
}

MeshData CreateCube() {
    const glm::vec3 x(1.0f, 0.0f, 0.0f);
    const glm::vec3 y(0.0f, 1.0f, 0.0f);
    const glm::vec3 z(0.0f, 0.0f, 1.0f);

    MeshData mesh;
    AddSquare(mesh, z * 0.5f, x, y);   // front
    AddSquare(mesh, -z * 0.5f, -x, y); // back
    AddSquare(mesh, x * 0.5f, -z, y);  // right
    AddSquare(mesh, -x * 0.5f, z, y);  // left
    AddSquare(mesh, y * 0.5f, x, -z);  // top
    AddSquare(mesh, -y * 0.5f, x, z);  // bottom
    return mesh;
}

MeshData CreatePlane() {
    MeshData mesh;
    AddSquare(mesh, glm::vec3(0.0f), glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    return mesh;
}

MeshData CreateSphere(int segments, int rings) {
    MeshData mesh;

    for (int ring = 0; ring <= rings; ++ring) {
        const float v = static_cast<float>(ring) / static_cast<float>(rings);
        const float polar = v * glm::pi<float>(); // 0 at the north pole

        for (int segment = 0; segment <= segments; ++segment) {
            const float u = static_cast<float>(segment) / static_cast<float>(segments);
            const float azimuth = u * glm::two_pi<float>();

            Vertex vertex;
            vertex.normal = {std::sin(polar) * std::cos(azimuth), std::cos(polar),
                             -std::sin(polar) * std::sin(azimuth)};
            vertex.position = vertex.normal * 0.5f;
            vertex.uv = {u, v};
            mesh.vertices.push_back(vertex);
        }
    }

    const auto verticesPerRing = static_cast<uint32_t>(segments + 1);
    for (uint32_t ring = 0; ring < static_cast<uint32_t>(rings); ++ring) {
        for (uint32_t segment = 0; segment < static_cast<uint32_t>(segments); ++segment) {
            const uint32_t top = ring * verticesPerRing + segment;
            const uint32_t bottom = top + verticesPerRing;

            // The triangles at the poles would have no area, so leave them out.
            if (ring != 0) {
                mesh.indices.insert(mesh.indices.end(), {top, bottom, top + 1});
            }
            if (ring != static_cast<uint32_t>(rings) - 1) {
                mesh.indices.insert(mesh.indices.end(), {top + 1, bottom, bottom + 1});
            }
        }
    }
    return mesh;
}

} // namespace RenderCore
