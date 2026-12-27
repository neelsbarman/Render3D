#include "RenderCore/Renderer/GraphicsApi.h"

#include <stdexcept>

namespace RenderCore {

std::string ToString(GraphicsApi api) {
    return api == GraphicsApi::OpenGL ? "OpenGL" : "DirectX11";
}

GraphicsApi ParseGraphicsApi(const std::string& name) {
    if (name == "OpenGL") {
        return GraphicsApi::OpenGL;
    }
    if (name == "DirectX11") {
        return GraphicsApi::DirectX11;
    }
    if (name == "DirectX12") {
        throw std::invalid_argument("DirectX12 is not implemented yet. Use OpenGL or DirectX11.");
    }
    throw std::invalid_argument("Unknown graphics API '" + name + "'. Use OpenGL or DirectX11.");
}

std::vector<GraphicsApi> GetCompiledApis() {
#ifdef _WIN32
    return {GraphicsApi::OpenGL, GraphicsApi::DirectX11};
#else
    return {GraphicsApi::OpenGL};
#endif
}

} // namespace RenderCore
