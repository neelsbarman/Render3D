#include "RenderCore/Scene/CameraController.h"

#include "RenderCore/Scene/Camera.h"
#include "RenderCore/Window/Input.h"

namespace RenderCore {

void UpdateCameraFromInput(Camera& camera, const Input& input, float deltaSeconds) {
    constexpr float kMoveSpeed = 4.0f;        // units per second
    constexpr float kMouseSensitivity = 0.15f; // degrees per pixel

    if (input.IsRightMouseDown()) {
        const glm::vec2 delta = input.GetMouseDelta() * kMouseSensitivity;
        camera.SetRotation(camera.GetYaw() + delta.x, camera.GetPitch() - delta.y);
    }

    glm::vec3 movement(0.0f);
    if (input.IsKeyDown(Key::W)) movement += camera.GetForward();
    if (input.IsKeyDown(Key::S)) movement -= camera.GetForward();
    if (input.IsKeyDown(Key::D)) movement += camera.GetRight();
    if (input.IsKeyDown(Key::A)) movement -= camera.GetRight();
    if (input.IsKeyDown(Key::E)) movement.y += 1.0f;
    if (input.IsKeyDown(Key::Q)) movement.y -= 1.0f;

    if (glm::length(movement) > 0.0f) {
        camera.SetPosition(camera.GetPosition() + glm::normalize(movement) * kMoveSpeed * deltaSeconds);
    }
}

} // namespace RenderCore
