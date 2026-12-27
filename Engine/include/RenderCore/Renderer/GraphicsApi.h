#pragma once

#include <string>
#include <vector>

namespace RenderCore {

enum class GraphicsApi { OpenGL, DirectX11 };

// Names used on the command line, in result files and by the backend.
std::string ToString(GraphicsApi api);

// Throws std::invalid_argument for an unknown or unimplemented API.
GraphicsApi ParseGraphicsApi(const std::string& name);

// APIs that were compiled into this build of the engine.
std::vector<GraphicsApi> GetCompiledApis();

} // namespace RenderCore
