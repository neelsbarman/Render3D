#pragma once

#include "RenderCore/Scene/Scene.h"

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

namespace RenderCore {

class AssetManager;

// Finds <directory>/<name>.json. Underscores are optional, so PBR_Scene finds PBRScene.json.
std::filesystem::path FindSceneFile(const std::filesystem::path& directory, const std::string& name);

// Builds a scene from its JSON file. objectCount overrides the size of the scene's object
// grid. Throws std::runtime_error with the file name if something is wrong.
std::unique_ptr<Scene> LoadScene(const std::filesystem::path& path, AssetManager& assets,
                                 std::optional<int> objectCount = std::nullopt);

} // namespace RenderCore
