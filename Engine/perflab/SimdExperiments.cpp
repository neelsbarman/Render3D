#include "PerfLab.h"

#include <iostream>

#ifdef _MSC_VER
#include <immintrin.h>
#include <intrin.h>
#endif

bool CpuSupportsAvx2() {
#ifdef _MSC_VER
    int registers[4] = {};
    __cpuid(registers, 0);
    if (registers[0] < 7) {
        return false;
    }

    __cpuid(registers, 1);
    const bool hasFma = (registers[2] & (1 << 12)) != 0;
    const bool hasOsSupport = (registers[2] & (1 << 27)) != 0 && (_xgetbv(0) & 0x6) == 0x6;
    __cpuidex(registers, 7, 0);
    const bool hasAvx2 = (registers[1] & (1 << 5)) != 0;
    return hasFma && hasOsSupport && hasAvx2;
#else
    return __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma");
#endif
}

namespace {

// The compiler does not vectorize this on its own: changing the order of float additions
// changes the rounding, which is not allowed by default.
float DotProductScalar(const float* a, const float* b, size_t count) {
    float sum = 0.0f;
    for (size_t i = 0; i < count; ++i) {
        sum += a[i] * b[i];
    }
    return sum;
}

} // namespace

// Dot product of vectors that fit into the L1 cache, so the memory is not the bottleneck.
void RunSimd(Report& report) {
    constexpr size_t kCount = 2048;
    constexpr int kPasses = 50'000;
    const std::vector<float> a(kCount, 0.5f);
    const std::vector<float> b(kCount, 0.25f);

    report.push_back({"SIMD dot product", "scalar", "2048 floats x 50k", MeasureMilliseconds([&] {
        for (int pass = 0; pass < kPasses; ++pass) {
            g_sink = DotProductScalar(a.data(), b.data(), kCount);
        }
    })});

    if (!CpuSupportsAvx2()) {
        std::cout << "This CPU has no AVX2 support, skipping the AVX2 variant.\n";
        return;
    }
    report.push_back({"SIMD dot product", "AVX2", "2048 floats x 50k", MeasureMilliseconds([&] {
        for (int pass = 0; pass < kPasses; ++pass) {
            g_sink = DotProductAvx2(a.data(), b.data(), kCount);
        }
    })});
}
