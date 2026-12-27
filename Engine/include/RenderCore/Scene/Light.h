#pragma once

#include "RenderCore/Renderer/Buffer.h"

#include <glm/glm.hpp>

namespace RenderCore {

// The values are used by the shaders, so do not reorder them.
enum class LightType { Directional = 0, Point = 1, Spot = 2 };

struct Light {
    LightType type = LightType::Directional;
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f, -1.0f, 0.0f};
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
    float range = 20.0f;             // point and spot lights
    float innerAngleDegrees = 20.0f; // spot lights, measured from the center
    float outerAngleDegrees = 30.0f;

    // Packs the light the way the shaders expect it.
    GpuLight ToGpuLight() const;
};

} // namespace RenderCore
