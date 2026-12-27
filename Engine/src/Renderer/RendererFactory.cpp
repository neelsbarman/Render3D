#include "RenderCore/Renderer/RendererFactory.h"

#include "Renderer/OpenGL/OpenGLRenderer.h"

#ifdef _WIN32
#include "DirectX11/DirectX11Renderer.h"
#endif

#include <stdexcept>

namespace RenderCore {

std::unique_ptr<IRenderer> CreateRenderer(GraphicsApi api) {
    if (api == GraphicsApi::OpenGL) {
        return std::make_unique<OpenGLRenderer>();
    }
#ifdef _WIN32
    if (api == GraphicsApi::DirectX11) {
        return std::make_unique<DirectX11Renderer>();
    }
#endif
    throw std::runtime_error(ToString(api) + " is not available on this platform");
}

} // namespace RenderCore
