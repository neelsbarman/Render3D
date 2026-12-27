#pragma once

#include "RenderCore/Renderer/IRenderer.h"

#include <filesystem>
#include <string>

namespace RenderCore {

// Saves rendered frames as PNG files.
class CaptureManager {
public:
    CaptureManager(IRenderer& renderer, const std::filesystem::path& outputDirectory);

    std::filesystem::path SaveScreenshot(const Framebuffer& framebuffer, const std::string& fileName);

private:
    IRenderer& m_renderer;
    std::filesystem::path m_outputDirectory;
};

} // namespace RenderCore
