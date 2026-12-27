// Compiled with AVX2 enabled. Nothing in this file may run before CpuSupportsAvx2() said yes.

#include "PerfLab.h"

#include <immintrin.h>

float DotProductAvx2(const float* a, const float* b, size_t count) {
    // Two registers with 8 floats each. A multiply-add takes several cycles to finish, so
    // with a single register every step would have to wait for the previous one.
    __m256 sum1 = _mm256_setzero_ps();
    __m256 sum2 = _mm256_setzero_ps();

    size_t i = 0;
    for (; i + 16 <= count; i += 16) {
        sum1 = _mm256_fmadd_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i), sum1);
        sum2 = _mm256_fmadd_ps(_mm256_loadu_ps(a + i + 8), _mm256_loadu_ps(b + i + 8), sum2);
    }

    alignas(32) float lanes[8];
    _mm256_store_ps(lanes, _mm256_add_ps(sum1, sum2));
    float sum = 0.0f;
    for (const float lane : lanes) {
        sum += lane;
    }
    for (; i < count; ++i) {
        sum += a[i] * b[i];
    }
    return sum;
}
