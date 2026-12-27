#include "RenderCore/Scene/Camera.h"
#include "RenderCore/Scene/Frustum.h"

#include <gtest/gtest.h>

using namespace RenderCore;

namespace {

glm::vec3 Project(const Camera& camera, const glm::vec3& point, bool zeroToOneDepth) {
    const glm::vec4 clip = camera.GetProjectionMatrix(1.0f, zeroToOneDepth) * camera.GetViewMatrix() * glm::vec4(point, 1.0f);
    return glm::vec3(clip) / clip.w;
}

} // namespace

TEST(CameraTests, LookAtPointsForwardAtTheTarget) {
    Camera camera;
    camera.SetPosition({3.0f, 2.0f, 1.0f});
    camera.LookAt({0.0f, 0.0f, 0.0f});

    const glm::vec3 expected = glm::normalize(glm::vec3(-3.0f, -2.0f, -1.0f));
    EXPECT_NEAR(glm::distance(camera.GetForward(), expected), 0.0f, 1e-5f);
}

TEST(CameraTests, TargetIsProjectedToTheCenter) {
    Camera camera;
    camera.SetPosition({3.0f, 2.0f, 1.0f});
    camera.LookAt({0.5f, 0.5f, -1.0f});

    const glm::vec3 projected = Project(camera, {0.5f, 0.5f, -1.0f}, false);
    EXPECT_NEAR(projected.x, 0.0f, 1e-4f);
    EXPECT_NEAR(projected.y, 0.0f, 1e-4f);
}

TEST(CameraTests, DepthRangeMatchesTheApi) {
    Camera camera;
    camera.SetPosition({0.0f, 0.0f, 0.0f});
    camera.SetPerspective(45.0f, 1.0f, 10.0f);

    EXPECT_NEAR(Project(camera, {0, 0, -1}, false).z, -1.0f, 1e-5f);
    EXPECT_NEAR(Project(camera, {0, 0, -10}, false).z, 1.0f, 1e-5f);
    EXPECT_NEAR(Project(camera, {0, 0, -1}, true).z, 0.0f, 1e-5f);
    EXPECT_NEAR(Project(camera, {0, 0, -10}, true).z, 1.0f, 1e-5f);
}

TEST(CameraTests, PitchIsLimited) {
    Camera camera;
    camera.SetRotation(0.0f, 200.0f);
    EXPECT_FLOAT_EQ(camera.GetPitch(), 89.0f);
}

TEST(FrustumTests, KeepsVisibleAndRejectsHiddenSpheres) {
    Camera camera;
    camera.SetPosition({0.0f, 0.0f, 5.0f});
    camera.SetPerspective(45.0f, 0.1f, 50.0f);

    for (const bool zeroToOneDepth : {false, true}) {
        const Frustum frustum(camera.GetProjectionMatrix(1.0f, zeroToOneDepth) * camera.GetViewMatrix());

        EXPECT_TRUE(frustum.Intersects({{0, 0, 0}, 1.0f}));
        EXPECT_FALSE(frustum.Intersects({{20, 0, 0}, 1.0f})) << "far to the right";
        EXPECT_FALSE(frustum.Intersects({{0, 0, 20}, 1.0f})) << "behind the camera";
        EXPECT_FALSE(frustum.Intersects({{0, 0, -60}, 1.0f})) << "behind the far plane";
        EXPECT_TRUE(frustum.Intersects({{20, 0, 0}, 25.0f})) << "large sphere that reaches into the view";
    }
}
