#include "RenderCore/Core/Application.h"
#include "RenderCore/Core/Logger.h"
#include "RenderCore/Testing/TestMode.h"

#include <iostream>

using namespace RenderCore;

namespace {

constexpr int kExitSuccess = 0;
constexpr int kExitFailure = 1;
constexpr int kExitInvalidArguments = 2;

} // namespace

int main(int argc, char** argv) {
    Config config;
    try {
        config = ParseCommandLine(std::vector<std::string>(argv + 1, argv + argc));
    } catch (const std::invalid_argument& error) {
        std::cerr << error.what() << '\n';
        return kExitInvalidArguments;
    }

    if (config.showHelp) {
        std::cout << GetHelpText();
        return kExitSuccess;
    }
    if (config.showVersion) {
        std::cout << RENDERCORE_VERSION << '\n';
        return kExitSuccess;
    }

    try {
        if (config.testMode) {
            return TestMode(config).Run();
        }
        Application application(config);
        application.Run();
        return kExitSuccess;
    } catch (const std::exception& error) {
        Logger::Error(error.what());
        return kExitFailure;
    }
}
