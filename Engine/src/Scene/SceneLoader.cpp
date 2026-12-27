#include "RenderCore/Scene/SceneLoader.h"

#include "RenderCore/Assets/AssetManager.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <stdexcept>

namespace RenderCore {

namespace {

using nlohmann::json;
using MaterialMap = std::map<std::string, std::shared_ptr<Material>>;

glm::vec3 ReadVec3(const json& object, const char* key, const glm::vec3& fallback) {
    if (!object.contains(key)) {
        return fallback;
    }
    const json& value = object.at(key);
    if (!value.is_array() || value.size() != 3) {
        throw std::runtime_error(std::string("'") + key + "' must be an array of 3 numbers");
    }
    return {value[0].get<float>(), value[1].get<float>(), value[2].get<float>()};
}

void ReadCamera(const json& object, Camera& camera) {
    camera.SetPosition(ReadVec3(object, "position", {0.0f, 1.0f, 5.0f}));
    camera.LookAt(ReadVec3(object, "target", glm::vec3(0.0f)));
    camera.SetPerspective(object.value("fov", 45.0f), object.value("near", 0.1f), object.value("far", 100.0f));
}

Light ReadLight(const json& object) {
    Light light;
    const std::string type = object.at("type");
    if (type == "directional") {
        light.type = LightType::Directional;
    } else if (type == "point") {
        light.type = LightType::Point;
    } else if (type == "spot") {
        light.type = LightType::Spot;
    } else {
        throw std::runtime_error("unknown light type '" + type + "'");
    }

    light.position = ReadVec3(object, "position", light.position);
    light.direction = ReadVec3(object, "direction", light.direction);
    light.color = ReadVec3(object, "color", light.color);
    light.intensity = object.value("intensity", light.intensity);
    light.range = object.value("range", light.range);
    light.innerAngleDegrees = object.value("innerAngle", light.innerAngleDegrees);
    light.outerAngleDegrees = object.value("outerAngle", light.outerAngleDegrees);
    return light;
}

std::shared_ptr<Material> ReadMaterial(const std::string& name, const json& object, AssetManager& assets) {
    auto material = std::make_shared<Material>();
    material->name = name;
    material->baseColor = glm::vec4(ReadVec3(object, "baseColor", glm::vec3(1.0f)), object.value("opacity", 1.0f));
    material->metallic = object.value("metallic", material->metallic);
    material->roughness = object.value("roughness", material->roughness);
    material->uvScale = object.value("uvScale", material->uvScale);
    material->unlit = object.value("unlit", material->unlit);
    material->shader = assets.GetShader(object.value("shader", std::string("basic")));

    if (object.contains("albedoTexture")) {
        material->albedoTexture = assets.GetTexture(object["albedoTexture"], TextureUsage::Color);
    }
    if (object.contains("normalTexture")) {
        material->normalTexture = assets.GetTexture(object["normalTexture"], TextureUsage::Data);
    }
    if (object.contains("roughnessTexture")) {
        material->roughnessTexture = assets.GetTexture(object["roughnessTexture"], TextureUsage::Data);
    }
    return material;
}

std::shared_ptr<Material> FindMaterial(const MaterialMap& materials, const std::string& name) {
    const auto found = materials.find(name);
    if (found == materials.end()) {
        throw std::runtime_error("unknown material '" + name + "'");
    }
    return found->second;
}

void ReadEntity(const json& object, Entity& parent, const MaterialMap& materials, AssetManager& assets) {
    Entity& entity = parent.AddChild(object.value("name", std::string("entity")));

    Transform& transform = entity.GetTransform();
    transform.position = ReadVec3(object, "position", transform.position);
    transform.rotationDegrees = ReadVec3(object, "rotation", transform.rotationDegrees);
    transform.scale = ReadVec3(object, "scale", transform.scale);
    entity.SetRotationSpeed(ReadVec3(object, "rotationSpeed", glm::vec3(0.0f)));
    entity.SetVisible(object.value("visible", true));

    if (object.contains("mesh")) {
        entity.AddMesh(assets.GetPrimitive(object["mesh"]), FindMaterial(materials, object.at("material")));
    }
    if (object.contains("model")) {
        // The scene can replace the materials that come with the model file.
        const std::shared_ptr<Material> replacement =
            object.contains("material") ? FindMaterial(materials, object["material"]) : nullptr;
        for (const MeshInstance& part : assets.GetModel(object["model"])) {
            entity.AddMesh(part.mesh, replacement ? replacement : part.material);
        }
    }
    if (object.contains("children")) {
        for (const json& child : object["children"]) {
            ReadEntity(child, entity, materials, assets);
        }
    }
}

// Fills a cube-shaped volume of fixed size with objects. More objects means smaller ones, so
// the covered screen area stays similar and mainly the number of draw calls changes.
void CreateGrid(const json& object, std::optional<int> objectCount, Entity& parent, const MaterialMap& materials,
                AssetManager& assets) {
    const int count = objectCount.value_or(object.value("count", 100));
    const float size = object.value("size", 10.0f);
    const int perAxis = static_cast<int>(std::ceil(std::cbrt(static_cast<double>(count)) - 1e-9));
    const float spacing = size / static_cast<float>(perAxis);

    const std::shared_ptr<Mesh> mesh = assets.GetPrimitive(object.at("mesh"));
    std::vector<std::shared_ptr<Material>> gridMaterials;
    for (const json& name : object.at("materials")) {
        gridMaterials.push_back(FindMaterial(materials, name));
    }
    if (gridMaterials.empty()) {
        throw std::runtime_error("the grid needs at least one material");
    }

    Entity& grid = parent.AddChild("grid");
    grid.SetRotationSpeed(ReadVec3(object, "rotationSpeed", glm::vec3(0.0f)));

    for (int i = 0; i < count; ++i) {
        const glm::vec3 cell(i % perAxis, (i / perAxis) % perAxis, i / (perAxis * perAxis));

        Entity& entity = grid.AddChild("object-" + std::to_string(i));
        entity.GetTransform().position = (cell + 0.5f) * spacing - size * 0.5f;
        entity.GetTransform().scale = glm::vec3(spacing * 0.5f);
        entity.AddMesh(mesh, gridMaterials[static_cast<size_t>(i) % gridMaterials.size()]);
    }
}

} // namespace

std::filesystem::path FindSceneFile(const std::filesystem::path& directory, const std::string& name) {
    const bool isPlainName = !name.empty() && std::all_of(name.begin(), name.end(), [](unsigned char character) {
        return std::isalnum(character) || character == '_' || character == '-';
    });
    if (!isPlainName) {
        throw std::runtime_error("Invalid scene name '" + name + "'");
    }

    std::string withoutUnderscores = name;
    std::erase(withoutUnderscores, '_');

    for (const std::string& candidate : {name, withoutUnderscores}) {
        const std::filesystem::path path = directory / (candidate + ".json");
        if (std::filesystem::exists(path)) {
            return path;
        }
    }
    throw std::runtime_error("Scene '" + name + "' was not found in " + directory.string());
}

std::unique_ptr<Scene> LoadScene(const std::filesystem::path& path, AssetManager& assets,
                                 std::optional<int> objectCount) {
    try {
        std::ifstream file(path);
        if (!file) {
            throw std::runtime_error("cannot open the file");
        }
        const json document = json::parse(file);

        auto scene = std::make_unique<Scene>(path.stem().string());
        scene->SetAmbientColor(ReadVec3(document, "ambient", scene->GetAmbientColor()));
        scene->SetBackgroundColor(ReadVec3(document, "background", scene->GetBackgroundColor()));
        ReadCamera(document.at("camera"), scene->GetCamera());

        for (const json& light : document.value("lights", json::array())) {
            scene->AddLight(ReadLight(light));
        }

        MaterialMap materials;
        // Needs its own variable: a temporary would be destroyed before the loop starts.
        const json materialList = document.value("materials", json::object());
        for (const auto& [name, material] : materialList.items()) {
            materials[name] = ReadMaterial(name, material, assets);
        }
        for (const json& entity : document.value("entities", json::array())) {
            ReadEntity(entity, scene->GetRoot(), materials, assets);
        }

        if (document.contains("grid")) {
            CreateGrid(document["grid"], objectCount, scene->GetRoot(), materials, assets);
        } else if (objectCount) {
            throw std::runtime_error("this scene has no object grid, so --objects cannot be used");
        }

        scene->Update(0.0f);
        return scene;
    } catch (const std::exception& error) {
        throw std::runtime_error("Scene " + path.filename().string() + ": " + error.what());
    }
}

} // namespace RenderCore
