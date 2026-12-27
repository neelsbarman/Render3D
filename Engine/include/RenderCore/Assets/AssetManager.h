#pragma once

#include "RenderCore/Renderer/IRenderer.h"
#include "RenderCore/Scene/Entity.h"

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace RenderCore {

// Loads shaders, textures, meshes and models, and makes sure each one is only loaded once.
class AssetManager {
public:
    AssetManager(IRenderer& renderer, const std::filesystem::path& resourceDirectory);

    std::shared_ptr<Shader> GetShader(const std::string& name);
    std::shared_ptr<Texture> GetTexture(const std::string& fileName, TextureUsage usage);
    std::shared_ptr<Mesh> GetPrimitive(const std::string& name); // cube, sphere or plane
    const std::vector<MeshInstance>& GetModel(const std::string& fileName);

private:
    std::shared_ptr<Mesh> UploadMesh(const MeshData& data);

    IRenderer& m_renderer;
    std::filesystem::path m_resourceDirectory;
    std::map<std::string, std::shared_ptr<Shader>> m_shaders;
    std::map<std::string, std::shared_ptr<Texture>> m_textures;
    std::map<std::string, std::shared_ptr<Mesh>> m_primitives;
    std::map<std::string, std::vector<MeshInstance>> m_models;
};

} // namespace RenderCore
