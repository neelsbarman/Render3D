#include "RenderCore/Assets/MeshFactory.h"

#include <gtest/gtest.h>

using namespace RenderCore;

namespace {

// Back-face culling only works if every triangle is counter-clockwise seen from the outside,
// which means that its geometric normal points the same way as the vertex normals.
void ExpectOutwardTriangles(const MeshData& mesh) {
    ASSERT_EQ(mesh.indices.size() % 3, 0u);
    for (size_t i = 0; i < mesh.indices.size(); i += 3) {
        ASSERT_LT(mesh.indices[i], mesh.vertices.size());
        const Vertex& a = mesh.vertices.at(mesh.indices[i]);
        const Vertex& b = mesh.vertices.at(mesh.indices[i + 1]);
        const Vertex& c = mesh.vertices.at(mesh.indices[i + 2]);
        const glm::vec3 faceNormal = glm::cross(b.position - a.position, c.position - a.position);
        EXPECT_GT(glm::dot(faceNormal, a.normal + b.normal + c.normal), 0.0f) << "triangle " << i / 3;
    }
}

} // namespace

TEST(MeshFactoryTests, CubeHasSixFaces) {
    const MeshData cube = CreateCube();
    EXPECT_EQ(cube.vertices.size(), 24u);
    EXPECT_EQ(cube.indices.size(), 36u);
    ExpectOutwardTriangles(cube);
}

TEST(MeshFactoryTests, PlaneFacesUp) {
    const MeshData plane = CreatePlane();
    EXPECT_EQ(plane.vertices.front().normal, glm::vec3(0.0f, 1.0f, 0.0f));
    ExpectOutwardTriangles(plane);
}

TEST(MeshFactoryTests, SphereVerticesLieOnTheSurface) {
    const MeshData sphere = CreateSphere(16, 8);
    for (const Vertex& vertex : sphere.vertices) {
        EXPECT_NEAR(glm::length(vertex.position), 0.5f, 1e-5f);
    }
    ExpectOutwardTriangles(sphere);
}

TEST(MeshFactoryTests, BoundingSphereContainsAllVertices) {
    const MeshData cube = CreateCube();
    const BoundingSphere bounds = CalculateBoundingSphere(cube.vertices);
    EXPECT_NEAR(bounds.radius, std::sqrt(0.75f), 1e-5f);
    EXPECT_FLOAT_EQ(CalculateBoundingSphere({}).radius, 0.0f);
}
