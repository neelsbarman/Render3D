#pragma once

#include "RenderCore/Renderer/IRenderer.h"

#include <memory>

namespace RenderCore {

// Creates the backend for the given API. It still has to be initialized with a window.
std::unique_ptr<IRenderer> CreateRenderer(GraphicsApi api);

} // namespace RenderCore
