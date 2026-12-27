#pragma once

#include "RenderCore/Renderer/Mesh.h"

#include <filesystem>
#include <string>
#include <vector>

namespace RenderCore {

struct ModelMaterial {
    std::string name;
    glm::vec4 baseColor{1.0f};
    float metallic = 0.0f;
    float roughness = 0.5f;
    std::string albedoTexture; // file name, empty if there is none
};

struct ModelPart {
    MeshData mesh;
    ModelMaterial material;
};

// Imports a model file with Assimp. The result is plain CPU data, so it does not need a GPU.
// Throws std::runtime_error if the file cannot be imported.
std::vector<ModelPart> LoadModelFile(const std::filesystem::path& path);

} // namespace RenderCore
