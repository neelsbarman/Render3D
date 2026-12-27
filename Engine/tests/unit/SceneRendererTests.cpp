#include "FakeRenderer.h"
#include "RenderCore/Renderer/SceneRenderer.h"

#include <gtest/gtest.h>

using namespace RenderCore;

class SceneRendererTests : public testing::Test {
protected:
    SceneRendererTests() {
        m_mesh = std::make_shared<Mesh>();
        m_mesh->vertexBuffer = m_renderer.CreateVertexBuffer(std::vector<Vertex>(3));
        m_mesh->indexBuffer = m_renderer.CreateIndexBuffer({0, 1, 2});
        m_mesh->bounds.radius = 0.5f;
        m_scene.GetCamera().SetPosition({0.0f, 0.0f, 10.0f});
    }

    void AddObject(const glm::vec3& position, float opacity) {
        const auto material = std::make_shared<Material>();
        material->shader = m_renderer.CreateShader({"", "basic"});
        material->baseColor.a = opacity;
        Entity& entity = m_scene.GetRoot().AddChild("object");
        entity.GetTransform().position = position;
        entity.AddMesh(m_mesh, material);
    }

    void Render() {
        SceneRenderer sceneRenderer(m_renderer, "", 100, 100);
        m_scene.Update(0.0f);
        m_renderer.BeginFrame();
        sceneRenderer.Render(m_scene);
    }

    float DrawnZ(size_t index) const { return m_renderer.draws.at(index).object.model[3].z; }

    FakeRenderer m_renderer;
    std::shared_ptr<Mesh> m_mesh;
    Scene m_scene{"test"};
};

TEST_F(SceneRendererTests, SortsOpaqueNearFirstAndTransparentFarFirst) {
    AddObject({0, 0, -3}, 0.5f);
    AddObject({0, 0, 1}, 1.0f);
    AddObject({0, 0, 3}, 0.5f);
    AddObject({0, 0, 5}, 1.0f);

    Render();

    ASSERT_EQ(m_renderer.draws.size(), 5u); // four objects and the tone mapping pass
    EXPECT_FLOAT_EQ(DrawnZ(0), 5.0f);
    EXPECT_FLOAT_EQ(DrawnZ(1), 1.0f);
    EXPECT_FLOAT_EQ(DrawnZ(2), -3.0f);
    EXPECT_FLOAT_EQ(DrawnZ(3), 3.0f);
    EXPECT_FALSE(m_renderer.draws[1].state.blending);
    EXPECT_TRUE(m_renderer.draws[2].state.blending);
}

TEST_F(SceneRendererTests, SkipsObjectsOutsideTheView) {
    AddObject({0, 0, 0}, 1.0f);
    AddObject({100, 0, 0}, 1.0f);

    Render();

    EXPECT_EQ(m_renderer.draws.size(), 2u); // the visible object and the tone mapping pass
}

TEST_F(SceneRendererTests, PassesTheLightCountToTheShader) {
    m_scene.AddLight({});
    m_scene.AddLight({});

    Render();

    EXPECT_FLOAT_EQ(m_renderer.frame.ambientColor.w, 2.0f);
}
