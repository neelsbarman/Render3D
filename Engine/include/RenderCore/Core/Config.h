#pragma once

#include "RenderCore/Renderer/GraphicsApi.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace RenderCore {

// Everything the engine can be told from the command line.
struct Config {
    GraphicsApi api = GraphicsApi::OpenGL;
    std::string scene = "CubeScene";
    int width = 1280;
    int height = 720;
    bool vsync = true;

    // Automated testing
    bool testMode = false;
    bool capture = false;
    bool benchmark = false;
    bool functionalTests = false;
    bool probe = false;
    int warmupFrames = 120;
    int benchmarkFrames = 600;
    int captureFrame = 60;
    std::optional<int> objectCount;
    std::filesystem::path outputDirectory;

    bool showHelp = false;
    bool showVersion = false;

    // Folder that contains shaders/, scenes/ and assets/.
    std::filesystem::path resourceDirectory;
};

// Throws std::invalid_argument with a readable message if an argument is wrong.
Config ParseCommandLine(const std::vector<std::string>& arguments);

std::string GetHelpText();

std::filesystem::path GetExecutableDirectory();

} // namespace RenderCore
