#pragma once

#include <filesystem>
#include <string>

namespace RenderCore {

enum class LogLevel { Info, Warning, Error };

// Writes messages to the console and, once a file is opened, to a log file as well.
class Logger {
public:
    static void OpenFile(const std::filesystem::path& path);
    static void CloseFile();

    static void Info(const std::string& message);
    static void Warning(const std::string& message);
    static void Error(const std::string& message);

private:
    static void Write(LogLevel level, const std::string& message);
};

} // namespace RenderCore
