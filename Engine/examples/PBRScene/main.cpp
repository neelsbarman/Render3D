// Shows the PBR material scene with the ready-made Application class.
// Pass DirectX11 as the first argument to use that API instead of OpenGL.

#include "RenderCore/Core/Application.h"
#include "RenderCore/Core/Logger.h"

using namespace RenderCore;

int main(int argc, char** argv) {
    try {
        Config config;
        config.scene = "PBRScene";
        config.resourceDirectory = GetExecutableDirectory();
        if (argc > 1) {
            config.api = ParseGraphicsApi(argv[1]);
        }

        Application application(config);
        application.Run();
        return 0;
    } catch (const std::exception& error) {
        Logger::Error(error.what());
        return 1;
    }
}
