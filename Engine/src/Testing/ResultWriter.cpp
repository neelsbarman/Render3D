#include "RenderCore/Testing/ResultWriter.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#endif

namespace RenderCore {

namespace {

using nlohmann::json;

void WriteJson(const std::filesystem::path& path, const json& document) {
    std::ofstream file(path);
    file << document.dump(2) << '\n';
    if (!file) {
        throw std::runtime_error("Cannot write " + path.string());
    }
}

std::string GetOperatingSystem() {
#ifdef _WIN32
    // GetVersionEx reports an old version for compatibility, so read the registry.
    char build[32] = {};
    DWORD size = sizeof(build);
    RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "CurrentBuildNumber",
                 RRF_RT_REG_SZ, nullptr, build, &size);
    const bool isWindows11 = std::atoi(build) >= 22000;
    return std::string(isWindows11 ? "Windows 11" : "Windows 10") + " (build " + build + ")";
#else
    std::ifstream file("/etc/os-release");
    std::string line;
    while (std::getline(file, line)) {
        const std::string key = "PRETTY_NAME=\"";
        if (line.starts_with(key)) {
            return line.substr(key.size(), line.size() - key.size() - 1);
        }
    }
    return "Linux";
#endif
}

json ToJson(const std::optional<double>& value) {
    return value ? json(*value) : json(nullptr);
}

json MetricsToJson(const BenchmarkMetrics& metrics) {
    return {
        {"frameCount", metrics.frameCount},
        {"averageFps", metrics.averageFps},
        {"averageFrameTimeMs", metrics.averageFrameTimeMs},
        {"p95FrameTimeMs", metrics.p95FrameTimeMs},
        {"cpuFrameTimeMs", metrics.cpuFrameTimeMs},
        {"gpuFrameTimeMs", ToJson(metrics.gpuFrameTimeMs)},
        {"drawCalls", metrics.drawCalls},
        {"objectCount", metrics.objectCount},
        {"memoryBytes", metrics.memoryBytes},
    };
}

void WriteMetrics(const Config& config, const TestRunResult& result) {
    json document = MetricsToJson(*result.metrics);

    // Results can only be compared if they were measured with the same workload.
    document["workload"] = {
        {"scene", config.scene},
        {"width", config.width},
        {"height", config.height},
        {"warmupFrames", config.warmupFrames},
        {"frames", config.benchmarkFrames},
    };

    json frameTimes = json::array();
    json cpuTimes = json::array();
    json gpuTimes = json::array();
    for (const FrameSample& sample : result.samples) {
        frameTimes.push_back(sample.frameTimeMs);
        cpuTimes.push_back(sample.cpuTimeMs);
        gpuTimes.push_back(ToJson(sample.gpuTimeMs));
    }
    document["samples"] = {{"frameTimeMs", frameTimes}, {"cpuTimeMs", cpuTimes}, {"gpuTimeMs", gpuTimes}};

    WriteJson(config.outputDirectory / "metrics.json", document);
}

void WriteEnvironment(const Config& config, const DeviceInfo& device) {
    WriteJson(config.outputDirectory / "environment.json",
              {
                  {"engineVersion", RENDERCORE_VERSION},
                  {"graphicsApi", ToString(config.api)},
                  {"apiVersion", device.apiVersion},
                  {"gpuName", device.gpuName},
                  {"gpuVendor", device.vendor},
                  {"driverVersion", device.driverVersion},
                  {"operatingSystem", GetOperatingSystem()},
#ifdef NDEBUG
                  {"buildType", "Release"},
#else
                  {"buildType", "Debug"},
#endif
              });
}

void WriteFunctionalResults(const Config& config, const std::vector<FunctionalTestResult>& tests) {
    json list = json::array();
    for (const FunctionalTestResult& test : tests) {
        list.push_back({
            {"name", test.name},
            {"status", test.passed ? "Passed" : "Failed"},
            {"durationMs", test.durationMs},
            {"errorMessage", test.errorMessage.empty() ? json(nullptr) : json(test.errorMessage)},
        });
    }
    WriteJson(config.outputDirectory / "functional.json", {{"tests", list}});
}

} // namespace

void WriteResultFiles(const Config& config, const TestRunResult& result) {
    json artifacts = {{"log", "engine.log"}};

    if (result.device) {
        WriteEnvironment(config, *result.device);
        artifacts["environment"] = "environment.json";
    }
    if (result.metrics) {
        WriteMetrics(config, result);
        artifacts["metrics"] = "metrics.json";
    }
    if (!result.functionalTests.empty()) {
        WriteFunctionalResults(config, result.functionalTests);
        artifacts["functional"] = "functional.json";
    }
    if (result.hasScreenshot) {
        artifacts["screenshot"] = "actual.png";
    }

    json document = {
        {"status", result.completed ? "Completed" : "Failed"},
        {"engineVersion", RENDERCORE_VERSION},
        {"graphicsApi", ToString(config.api)},
        {"scene", config.scene},
        {"resolution", {{"width", config.width}, {"height", config.height}}},
        {"durationMs", result.durationMs},
        {"errorMessage", result.errorMessage.empty() ? json(nullptr) : json(result.errorMessage)},
        {"artifacts", artifacts},
    };
    if (result.metrics) {
        document["metrics"] = MetricsToJson(*result.metrics);
    }
    WriteJson(config.outputDirectory / "result.json", document);
}

} // namespace RenderCore
