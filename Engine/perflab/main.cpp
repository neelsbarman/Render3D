// RenderCore Performance Lab
//
// Usage: RenderCorePerfLab [--cpu-only] [--output results.json]

#include "PerfLab.h"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <fstream>
#include <iostream>

namespace {

void PrintReport(const Report& report) {
    std::string currentExperiment;
    for (const Measurement& entry : report) {
        if (entry.experiment != currentExperiment) {
            currentExperiment = entry.experiment;
            std::printf("\n%s\n", currentExperiment.c_str());
        }
        std::printf("  %-20s %-20s %10.3f ms\n", entry.size.c_str(), entry.variant.c_str(), entry.milliseconds);
    }
}

bool SaveReport(const Report& report, const std::string& path) {
    nlohmann::json document = nlohmann::json::array();
    for (const Measurement& entry : report) {
        document.push_back({{"experiment", entry.experiment}, {"variant", entry.variant}, {"size", entry.size},
                            {"milliseconds", entry.milliseconds}});
    }
    std::ofstream file(path);
    file << document.dump(2) << '\n';
    return static_cast<bool>(file);
}

} // namespace

int main(int argc, char** argv) {
    bool cpuOnly = false;
    std::string outputPath;
    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i];
        if (option == "--cpu-only") {
            cpuOnly = true;
        } else if (option == "--output" && i + 1 < argc) {
            outputPath = argv[++i];
        } else {
            std::cerr << "Usage: RenderCorePerfLab [--cpu-only] [--output results.json]\n";
            return 2;
        }
    }

    try {
        Report report;
        RunMemoryAccess(report);
        RunDataLayout(report);
        RunMatrixMultiplication(report);
        RunSimd(report);
        if (!cpuOnly) {
            RunCpuVersusGpu(report);
            RunDrawCalls(report);
            RunSceneComplexity(report);
        }

        PrintReport(report);
        if (!outputPath.empty() && !SaveReport(report, outputPath)) {
            std::cerr << "Cannot write " << outputPath << '\n';
            return 1;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
