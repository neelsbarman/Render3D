#include "RenderCore/Assets/ModelLoader.h"

#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <stdexcept>

namespace RenderCore {

namespace {

MeshData ConvertMesh(const aiMesh& source) {
    MeshData mesh;
    mesh.vertices.reserve(source.mNumVertices);
    mesh.indices.reserve(static_cast<size_t>(source.mNumFaces) * 3);

    for (unsigned int i = 0; i < source.mNumVertices; ++i) {
        Vertex vertex;
        vertex.position = {source.mVertices[i].x, source.mVertices[i].y, source.mVertices[i].z};
        if (source.HasNormals()) {
            vertex.normal = {source.mNormals[i].x, source.mNormals[i].y, source.mNormals[i].z};
        }
        if (source.HasTextureCoords(0)) {
            vertex.uv = {source.mTextureCoords[0][i].x, source.mTextureCoords[0][i].y};
        }
        mesh.vertices.push_back(vertex);
    }

    for (unsigned int i = 0; i < source.mNumFaces; ++i) {
        const aiFace& face = source.mFaces[i];
        mesh.indices.insert(mesh.indices.end(), face.mIndices, face.mIndices + face.mNumIndices);
    }
    return mesh;
}

ModelMaterial ConvertMaterial(const aiMaterial& source) {
    ModelMaterial material;
    material.name = source.GetName().C_Str();

    aiColor4D color;
    if (source.Get(AI_MATKEY_BASE_COLOR, color) == aiReturn_SUCCESS ||
        source.Get(AI_MATKEY_COLOR_DIFFUSE, color) == aiReturn_SUCCESS) {
        material.baseColor = {color.r, color.g, color.b, color.a};
    }
    source.Get(AI_MATKEY_METALLIC_FACTOR, material.metallic);
    source.Get(AI_MATKEY_ROUGHNESS_FACTOR, material.roughness);

    aiString texture;
    if (source.GetTexture(aiTextureType_DIFFUSE, 0, &texture) == aiReturn_SUCCESS) {
        material.albedoTexture = texture.C_Str();
    }
    return material;
}

} // namespace

std::vector<ModelPart> LoadModelFile(const std::filesystem::path& path) {
    Assimp::Importer importer;
    // Lines and points cannot be drawn as triangles, so drop them.
    importer.SetPropertyInteger(AI_CONFIG_PP_SBP_REMOVE, aiPrimitiveType_LINE | aiPrimitiveType_POINT);

    const aiScene* scene = importer.ReadFile(
        path.string(), aiProcess_Triangulate | aiProcess_SortByPType | aiProcess_GenSmoothNormals |
                           aiProcess_JoinIdenticalVertices | aiProcess_PreTransformVertices | aiProcess_FlipUVs);
    if (!scene || scene->mNumMeshes == 0) {
        throw std::runtime_error("Cannot load model " + path.string() + ": " + importer.GetErrorString());
    }

    std::vector<ModelPart> parts;
    for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
        const aiMesh& mesh = *scene->mMeshes[i];
        parts.push_back({ConvertMesh(mesh), ConvertMaterial(*scene->mMaterials[mesh.mMaterialIndex])});
    }
    return parts;
}

} // namespace RenderCore
