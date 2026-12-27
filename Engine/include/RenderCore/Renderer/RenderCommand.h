#pragma once

#include "RenderCore/Renderer/Material.h"
#include "RenderCore/Renderer/Mesh.h"

#include <glm/glm.hpp>

namespace RenderCore {

// One object to draw. The scene is turned into a list of these every frame.
struct RenderCommand {
    const Mesh* mesh = nullptr;
    const Material* material = nullptr;
    glm::mat4 modelMatrix{1.0f};
    float distanceToCamera = 0.0f;
};

} // namespace RenderCore
