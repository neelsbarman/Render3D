#include "RenderCore/Scene/Transform.h"

#include <glm/gtc/matrix_transform.hpp>

namespace RenderCore {

glm::mat4 Transform::GetMatrix() const {
    glm::mat4 matrix = glm::translate(glm::mat4(1.0f), position);
    matrix = glm::rotate(matrix, glm::radians(rotationDegrees.z), glm::vec3(0.0f, 0.0f, 1.0f));
    matrix = glm::rotate(matrix, glm::radians(rotationDegrees.y), glm::vec3(0.0f, 1.0f, 0.0f));
    matrix = glm::rotate(matrix, glm::radians(rotationDegrees.x), glm::vec3(1.0f, 0.0f, 0.0f));
    return glm::scale(matrix, scale);
}

} // namespace RenderCore
