#pragma once

#include <algorithm>
#include <chrono>
#include <functional>
#include <string>
#include <vector>

// One line of the report.
struct Measurement {
    std::string experiment;
    std::string variant;
    std::string size;
    double milliseconds = 0.0;
};

using Report = std::vector<Measurement>;

// Runs the function several times and returns the median. The median ignores the odd run
// that was interrupted by another process. The first run only fills the caches.
inline double MeasureMilliseconds(const std::function<void()>& function, int repetitions = 7) {
    function();

    std::vector<double> times;
    for (int i = 0; i < repetitions; ++i) {
        const auto start = std::chrono::steady_clock::now();
        function();
        times.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
    }
    std::sort(times.begin(), times.end());
    return times[times.size() / 2];
}

// Results are written here so the compiler cannot remove the measured work.
inline volatile float g_sink = 0.0f;

// Row-major square matrices.
std::vector<float> CreateRandomMatrix(int size, unsigned seed);
void MultiplyBasic(const std::vector<float>& a, const std::vector<float>& b, std::vector<float>& result, int size);
void MultiplyBlocked(const std::vector<float>& a, const std::vector<float>& b, std::vector<float>& result, int size);

bool CpuSupportsAvx2();
float DotProductAvx2(const float* a, const float* b, size_t count);

void RunMemoryAccess(Report& report);
void RunDataLayout(Report& report);
void RunMatrixMultiplication(Report& report);
void RunSimd(Report& report);
void RunCpuVersusGpu(Report& report);
void RunDrawCalls(Report& report);
void RunSceneComplexity(Report& report);
