#include "RenderCore/Core/Config.h"

#include <charconv>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#endif

namespace RenderCore {

namespace {

constexpr int kMaxResolution = 8192;

int ParseInteger(const std::string& option, const std::string& text, int minimum, int maximum) {
    int value = 0;
    const char* end = text.data() + text.size();
    const auto [position, error] = std::from_chars(text.data(), end, value);

    if (error != std::errc() || position != end || value < minimum || value > maximum) {
        throw std::invalid_argument(option + " expects a whole number between " + std::to_string(minimum) +
                                    " and " + std::to_string(maximum) + ", got '" + text + "'");
    }
    return value;
}

void ParseResolution(const std::string& text, Config& config) {
    const size_t separator = text.find('x');
    if (separator == std::string::npos) {
        throw std::invalid_argument("--resolution expects WIDTHxHEIGHT, got '" + text + "'");
    }
    config.width = ParseInteger("--resolution", text.substr(0, separator), 16, kMaxResolution);
    config.height = ParseInteger("--resolution", text.substr(separator + 1), 16, kMaxResolution);
}

} // namespace

Config ParseCommandLine(const std::vector<std::string>& arguments) {
    Config config;
    config.resourceDirectory = GetExecutableDirectory();

    for (size_t i = 0; i < arguments.size(); ++i) {
        const std::string& option = arguments[i];

        auto nextValue = [&]() -> const std::string& {
            if (i + 1 >= arguments.size()) {
                throw std::invalid_argument(option + " needs a value");
            }
            return arguments[++i];
        };

        if (option == "--api") {
            config.api = ParseGraphicsApi(nextValue());
        } else if (option == "--scene") {
            config.scene = nextValue();
        } else if (option == "--resolution") {
            ParseResolution(nextValue(), config);
        } else if (option == "--no-vsync") {
            config.vsync = false;
        } else if (option == "--test-mode") {
            config.testMode = true;
        } else if (option == "--capture") {
            config.capture = true;
        } else if (option == "--benchmark") {
            config.benchmark = true;
        } else if (option == "--functional") {
            config.functionalTests = true;
        } else if (option == "--probe") {
            config.probe = true;
        } else if (option == "--warmup") {
            config.warmupFrames = ParseInteger(option, nextValue(), 0, 100000);
        } else if (option == "--frames") {
            config.benchmarkFrames = ParseInteger(option, nextValue(), 1, 1000000);
        } else if (option == "--capture-frame") {
            config.captureFrame = ParseInteger(option, nextValue(), 0, 100000);
        } else if (option == "--objects") {
            config.objectCount = ParseInteger(option, nextValue(), 1, 100000);
        } else if (option == "--output") {
            config.outputDirectory = nextValue();
        } else if (option == "--help") {
            config.showHelp = true;
        } else if (option == "--version") {
            config.showVersion = true;
        } else {
            throw std::invalid_argument("Unknown option '" + option + "'. Run with --help for the list.");
        }
    }

    const bool needsTestMode = config.capture || config.benchmark || config.functionalTests || config.probe;
    if (needsTestMode && !config.testMode) {
        throw std::invalid_argument("--capture, --benchmark, --functional and --probe need --test-mode");
    }
    if (config.testMode && !needsTestMode) {
        throw std::invalid_argument("--test-mode needs --capture, --benchmark, --functional or --probe");
    }
    if (config.testMode && config.outputDirectory.empty()) {
        throw std::invalid_argument("--test-mode needs --output DIRECTORY");
    }

    return config;
}

std::string GetHelpText() {
    return
        "RenderCore " RENDERCORE_VERSION "\n"
        "\n"
        "Usage: RenderCore [options]\n"
        "\n"
        "  --api NAME            OpenGL or DirectX11 (default OpenGL)\n"
        "  --scene NAME          Scene file in scenes/, without .json (default CubeScene)\n"
        "  --resolution WxH      Render size (default 1280x720)\n"
        "  --objects N           Number of objects, for scenes with an object grid\n"
        "  --no-vsync            Do not wait for the display refresh\n"
        "\n"
        "Automated testing (no visible window):\n"
        "  --test-mode           Run without user input and write result files\n"
        "  --output DIR          Folder for the result files (required in test mode)\n"
        "  --capture             Save a screenshot as actual.png\n"
        "  --capture-frame N     Frame to capture (default 60)\n"
        "  --benchmark           Measure frame times and write metrics.json\n"
        "  --warmup N            Frames to skip before measuring (default 120)\n"
        "  --frames N            Frames to measure (default 600)\n"
        "  --functional          Run the functional graphics checks\n"
        "  --probe               Only check that the graphics API works on this machine\n"
        "\n"
        "  --help, --version\n"
        "\n"
        "Controls: WASD move, Q/E down/up, hold right mouse button to look,\n"
        "          F12 screenshot, Esc quit\n";
}

std::filesystem::path GetExecutableDirectory() {
#ifdef _WIN32
    wchar_t buffer[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (length == 0 || length == MAX_PATH) {
        return std::filesystem::current_path();
    }
    return std::filesystem::path(buffer).parent_path();
#else
    return std::filesystem::read_symlink("/proc/self/exe").parent_path();
#endif
}

} // namespace RenderCore
