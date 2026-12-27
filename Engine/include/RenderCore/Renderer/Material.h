#pragma once

#include "RenderCore/Renderer/Shader.h"
#include "RenderCore/Renderer/Texture.h"

#include <glm/glm.hpp>

#include <memory>
#include <string>

namespace RenderCore {

// Describes how a surface looks. Textures are optional and multiply the plain values.
struct Material {
    std::string name;
    glm::vec4 baseColor{1.0f}; // alpha below 1 makes the object transparent
    float metallic = 0.0f;
    float roughness = 0.5f;
    float uvScale = 1.0f;
    bool unlit = false;

    std::shared_ptr<Shader> shader;
    std::shared_ptr<Texture> albedoTexture;
    std::shared_ptr<Texture> normalTexture;
    std::shared_ptr<Texture> roughnessTexture;

    bool IsTransparent() const { return baseColor.a < 1.0f; }
};

} // namespace RenderCore
