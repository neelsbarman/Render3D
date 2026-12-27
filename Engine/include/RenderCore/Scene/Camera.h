#pragma once

#include <glm/glm.hpp>

namespace RenderCore {

// Perspective camera. Yaw and pitch are in degrees; yaw -90 looks along -Z.
class Camera {
public:
    void SetPosition(const glm::vec3& position) { m_position = position; }
    void SetRotation(float yaw, float pitch);
    void LookAt(const glm::vec3& target);
    void SetPerspective(float verticalFovDegrees, float nearPlane, float farPlane);

    const glm::vec3& GetPosition() const { return m_position; }
    float GetYaw() const { return m_yaw; }
    float GetPitch() const { return m_pitch; }
    glm::vec3 GetForward() const;
    glm::vec3 GetRight() const;

    glm::mat4 GetViewMatrix() const;

    // zeroToOneDepth selects the DirectX depth range instead of the OpenGL one.
    glm::mat4 GetProjectionMatrix(float aspectRatio, bool zeroToOneDepth) const;

private:
    glm::vec3 m_position{0.0f, 0.0f, 5.0f};
    float m_yaw = -90.0f;
    float m_pitch = 0.0f;
    float m_fov = 45.0f;
    float m_nearPlane = 0.1f;
    float m_farPlane = 100.0f;
};

} // namespace RenderCore
