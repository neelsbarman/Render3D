#include "RenderCore/Core/Logger.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace RenderCore {

namespace {

std::ofstream g_logFile;

std::string CurrentTime() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t seconds = std::chrono::system_clock::to_time_t(now);
    const auto milliseconds =
        std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;

    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &seconds);
#else
    localtime_r(&seconds, &local);
#endif

    char text[32];
    std::snprintf(text, sizeof(text), "%02d:%02d:%02d.%03d",
                  local.tm_hour, local.tm_min, local.tm_sec, static_cast<int>(milliseconds));
    return text;
}

const char* LevelName(LogLevel level) {
    switch (level) {
        case LogLevel::Info: return "INFO ";
        case LogLevel::Warning: return "WARN ";
        case LogLevel::Error: return "ERROR";
    }
    return "?";
}

} // namespace

void Logger::OpenFile(const std::filesystem::path& path) {
    g_logFile.close();
    g_logFile.open(path, std::ios::trunc);
    if (!g_logFile) {
        throw std::runtime_error("Cannot open log file: " + path.string());
    }
}

void Logger::CloseFile() {
    g_logFile.close();
}

void Logger::Info(const std::string& message) { Write(LogLevel::Info, message); }
void Logger::Warning(const std::string& message) { Write(LogLevel::Warning, message); }
void Logger::Error(const std::string& message) { Write(LogLevel::Error, message); }

void Logger::Write(LogLevel level, const std::string& message) {
    const std::string line = "[" + CurrentTime() + "] [" + LevelName(level) + "] " + message;

    std::ostream& console = (level == LogLevel::Error) ? std::cerr : std::cout;
    console << line << std::endl;

    // Flush every line so the log is still useful if the engine crashes.
    if (g_logFile.is_open()) {
        g_logFile << line << std::endl;
    }
}

} // namespace RenderCore
