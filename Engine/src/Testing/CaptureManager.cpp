#include "RenderCore/Testing/CaptureManager.h"

#include "RenderCore/Core/Logger.h"

namespace RenderCore {

CaptureManager::CaptureManager(IRenderer& renderer, const std::filesystem::path& outputDirectory)
    : m_renderer(renderer), m_outputDirectory(outputDirectory) {}

std::filesystem::path CaptureManager::SaveScreenshot(const Framebuffer& framebuffer, const std::string& fileName) {
    const std::filesystem::path path = m_outputDirectory / fileName;
    SavePng(m_renderer.ReadPixels(framebuffer), path);
    Logger::Info("Saved screenshot " + path.string());
    return path;
}

} // namespace RenderCore
