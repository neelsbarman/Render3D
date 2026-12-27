#include "RenderCore/Scene/Scene.h"

#include <gtest/gtest.h>

using namespace RenderCore;

namespace {

glm::vec3 WorldPosition(const Entity& entity) {
    return glm::vec3(entity.GetWorldMatrix()[3]);
}

} // namespace

TEST(TransformTests, AppliesScaleThenRotationThenTranslation) {
    Transform transform;
    transform.position = {10.0f, 0.0f, 0.0f};
    transform.rotationDegrees = {0.0f, 90.0f, 0.0f};
    transform.scale = {2.0f, 2.0f, 2.0f};

    // (1,0,0) -> scaled (2,0,0) -> rotated (0,0,-2) -> moved (10,0,-2)
    const glm::vec3 result(transform.GetMatrix() * glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
    EXPECT_NEAR(glm::distance(result, glm::vec3(10.0f, 0.0f, -2.0f)), 0.0f, 1e-5f);
}

TEST(SceneTests, ChildrenFollowTheirParent) {
    Scene scene("test");
    Entity& parent = scene.GetRoot().AddChild("parent");
    parent.GetTransform().position = {5.0f, 0.0f, 0.0f};
    parent.GetTransform().rotationDegrees = {0.0f, 180.0f, 0.0f};
    Entity& child = parent.AddChild("child");
    child.GetTransform().position = {1.0f, 0.0f, 0.0f};

    scene.Update(0.0f);

    EXPECT_NEAR(glm::distance(WorldPosition(child), glm::vec3(4.0f, 0.0f, 0.0f)), 0.0f, 1e-5f);
}

TEST(SceneTests, RotationSpeedDependsOnTime) {
    Scene scene("test");
    Entity& entity = scene.GetRoot().AddChild("spinner");
    entity.SetRotationSpeed({0.0f, 90.0f, 0.0f});

    scene.Update(0.5f);

    EXPECT_FLOAT_EQ(entity.GetTransform().rotationDegrees.y, 45.0f);
}

TEST(SceneTests, HiddenEntitiesHideTheirChildren) {
    Scene scene("test");
    const auto mesh = std::make_shared<Mesh>();
    const auto material = std::make_shared<Material>();
    scene.GetRoot().AddChild("visible").AddMesh(mesh, material);
    Entity& hidden = scene.GetRoot().AddChild("hidden");
    hidden.AddChild("child").AddMesh(mesh, material);

    EXPECT_EQ(scene.GetObjectCount(), 2);
    hidden.SetVisible(false);
    EXPECT_EQ(scene.GetObjectCount(), 1);
}

TEST(SceneTests, RejectsTooManyLights) {
    Scene scene("test");
    for (int i = 0; i < kMaxLights; ++i) {
        scene.AddLight({});
    }
    EXPECT_THROW(scene.AddLight({}), std::runtime_error);
}

TEST(LightTests, PacksValuesForTheShader) {
    Light light;
    light.type = LightType::Spot;
    light.direction = {0.0f, -2.0f, 0.0f};
    light.color = {1.0f, 0.5f, 0.0f};
    light.intensity = 4.0f;
    light.range = 12.0f;
    light.outerAngleDegrees = 60.0f;

    const GpuLight packed = light.ToGpuLight();

    EXPECT_FLOAT_EQ(packed.position.w, 2.0f);
    EXPECT_EQ(packed.direction, glm::vec4(0.0f, -1.0f, 0.0f, 12.0f));
    EXPECT_EQ(packed.color, glm::vec4(4.0f, 2.0f, 0.0f, 0.0f));
    EXPECT_NEAR(packed.coneAngles.y, 0.5f, 1e-5f);
}
