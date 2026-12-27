#include "RenderCore/Scene/Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>

namespace RenderCore {

namespace {

const glm::vec3 kWorldUp(0.0f, 1.0f, 0.0f);

} // namespace

void Camera::SetRotation(float yaw, float pitch) {
    m_yaw = yaw;
    m_pitch = std::clamp(pitch, -89.0f, 89.0f); // looking straight up or down has no "right"
}

void Camera::LookAt(const glm::vec3& target) {
    const glm::vec3 offset = target - m_position;
    if (glm::length(offset) < 0.0001f) {
        return;
    }
    const glm::vec3 direction = glm::normalize(offset);
    SetRotation(glm::degrees(std::atan2(direction.z, direction.x)), glm::degrees(std::asin(direction.y)));
}

void Camera::SetPerspective(float verticalFovDegrees, float nearPlane, float farPlane) {
    m_fov = verticalFovDegrees;
    m_nearPlane = nearPlane;
    m_farPlane = farPlane;
}

glm::vec3 Camera::GetForward() const {
    const float yaw = glm::radians(m_yaw);
    const float pitch = glm::radians(m_pitch);
    return {std::cos(yaw) * std::cos(pitch), std::sin(pitch), std::sin(yaw) * std::cos(pitch)};
}

glm::vec3 Camera::GetRight() const {
    return glm::normalize(glm::cross(GetForward(), kWorldUp));
}

glm::mat4 Camera::GetViewMatrix() const {
    return glm::lookAt(m_position, m_position + GetForward(), kWorldUp);
}

glm::mat4 Camera::GetProjectionMatrix(float aspectRatio, bool zeroToOneDepth) const {
    const float fov = glm::radians(m_fov);
    return zeroToOneDepth ? glm::perspectiveRH_ZO(fov, aspectRatio, m_nearPlane, m_farPlane)
                          : glm::perspectiveRH_NO(fov, aspectRatio, m_nearPlane, m_farPlane);
}

} // namespace RenderCore
