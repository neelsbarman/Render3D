#include "RenderCore/Scene/Light.h"

#include <cmath>

namespace RenderCore {

GpuLight Light::ToGpuLight() const {
    GpuLight result;
    result.position = glm::vec4(position, static_cast<float>(type));
    result.direction = glm::vec4(glm::normalize(direction), range);
    result.color = glm::vec4(color * intensity, 0.0f);
    result.coneAngles = {std::cos(glm::radians(innerAngleDegrees)), std::cos(glm::radians(outerAngleDegrees)),
                         0.0f, 0.0f};
    return result;
}

} // namespace RenderCore
