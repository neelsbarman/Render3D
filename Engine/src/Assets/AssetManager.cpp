#include "RenderCore/Assets/AssetManager.h"

#include "RenderCore/Assets/MeshFactory.h"
#include "RenderCore/Assets/ModelLoader.h"

#include <stdexcept>

namespace RenderCore {

AssetManager::AssetManager(IRenderer& renderer, const std::filesystem::path& resourceDirectory)
    : m_renderer(renderer), m_resourceDirectory(resourceDirectory) {}

std::shared_ptr<Shader> AssetManager::GetShader(const std::string& name) {
    std::shared_ptr<Shader>& shader = m_shaders[name];
    if (!shader) {
        shader = m_renderer.CreateShader({m_resourceDirectory / "shaders", name});
    }
    return shader;
}

std::shared_ptr<Texture> AssetManager::GetTexture(const std::string& fileName, TextureUsage usage) {
    // The same image can be needed as color and as data, which are different GPU textures.
    std::shared_ptr<Texture>& texture = m_textures[fileName + (usage == TextureUsage::Color ? "|color" : "|data")];
    if (!texture) {
        const Image image = LoadImageFile(m_resourceDirectory / "assets" / "textures" / fileName);
        texture = m_renderer.CreateTexture(image, usage);
    }
    return texture;
}

std::shared_ptr<Mesh> AssetManager::GetPrimitive(const std::string& name) {
    std::shared_ptr<Mesh>& mesh = m_primitives[name];
    if (!mesh) {
        if (name == "cube") {
            mesh = UploadMesh(CreateCube());
        } else if (name == "sphere") {
            mesh = UploadMesh(CreateSphere());
        } else if (name == "plane") {
            mesh = UploadMesh(CreatePlane());
        } else {
            throw std::runtime_error("unknown mesh '" + name + "', use cube, sphere or plane");
        }
    }
    return mesh;
}

const std::vector<MeshInstance>& AssetManager::GetModel(const std::string& fileName) {
    std::vector<MeshInstance>& model = m_models[fileName];
    if (model.empty()) {
        for (const ModelPart& part : LoadModelFile(m_resourceDirectory / "assets" / "models" / fileName)) {
            auto material = std::make_shared<Material>();
            material->name = part.material.name;
            material->baseColor = part.material.baseColor;
            material->metallic = part.material.metallic;
            material->roughness = part.material.roughness;
            material->shader = GetShader("basic");
            if (!part.material.albedoTexture.empty()) {
                const std::string texture = std::filesystem::path(part.material.albedoTexture).filename().string();
                material->albedoTexture = GetTexture(texture, TextureUsage::Color);
            }
            model.push_back({UploadMesh(part.mesh), material});
        }
    }
    return model;
}

std::shared_ptr<Mesh> AssetManager::UploadMesh(const MeshData& data) {
    auto mesh = std::make_shared<Mesh>();
    mesh->vertexBuffer = m_renderer.CreateVertexBuffer(data.vertices);
    mesh->indexBuffer = m_renderer.CreateIndexBuffer(data.indices);
    mesh->bounds = CalculateBoundingSphere(data.vertices);
    return mesh;
}

} // namespace RenderCore
