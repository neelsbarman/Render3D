#pragma once

#include <glm/glm.hpp>

namespace RenderCore {

// Position, rotation and scale relative to the parent entity.
struct Transform {
    glm::vec3 position{0.0f};
    glm::vec3 rotationDegrees{0.0f}; // applied around X, then Y, then Z
    glm::vec3 scale{1.0f};

    glm::mat4 GetMatrix() const;
};

} // namespace RenderCore
