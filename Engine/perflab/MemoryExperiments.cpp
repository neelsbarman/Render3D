#include "PerfLab.h"

#include <cstdint>
#include <numeric>
#include <random>

// Reads the same numbers in order and in random order. Neighbouring values share a 64 byte
// cache line and the CPU prefetches the next ones, so sequential access is much faster as
// soon as the data no longer fits into the caches.
void RunMemoryAccess(Report& report) {
    for (const size_t kilobytes : {32, 1024, 65536}) {
        const size_t count = kilobytes * 1024 / sizeof(uint32_t);
        std::vector<uint32_t> values(count, 1);

        std::vector<uint32_t> sequentialOrder(count);
        std::iota(sequentialOrder.begin(), sequentialOrder.end(), 0u);
        std::vector<uint32_t> randomOrder = sequentialOrder;
        std::shuffle(randomOrder.begin(), randomOrder.end(), std::mt19937(42));

        // Always about 16 million reads, so the times of all sizes can be compared.
        const size_t passes = 16 * 1024 * 1024 / count;
        auto readAll = [&](const std::vector<uint32_t>& order) {
            uint32_t sum = 0;
            for (size_t pass = 0; pass < passes; ++pass) {
                for (const uint32_t index : order) {
                    sum += values[index];
                }
            }
            g_sink = static_cast<float>(sum);
        };

        const std::string size = std::to_string(kilobytes) + " KB";
        report.push_back({"Memory access", "sequential", size, MeasureMilliseconds([&] { readAll(sequentialOrder); }, 5)});
        report.push_back({"Memory access", "random", size, MeasureMilliseconds([&] { readAll(randomOrder); }, 5)});
    }
}

namespace {

struct Particle {
    float position[3];
    float velocity[3];
    float color[4];
    float age;
    float mass;
};

} // namespace

// Moves particles along X. The Array of Structures loads the whole 48 byte particle to use
// 8 bytes of it, the Structure of Arrays only loads what the loop needs.
void RunDataLayout(Report& report) {
    constexpr size_t kCount = 2'000'000;
    constexpr float kTimeStep = 0.016f;

    std::vector<Particle> particles(kCount, Particle{{0, 0, 0}, {1, 1, 1}, {1, 1, 1, 1}, 0, 1});
    std::vector<float> positionX(kCount, 0.0f);
    std::vector<float> velocityX(kCount, 1.0f);

    const double structuresTime = MeasureMilliseconds([&] {
        for (Particle& particle : particles) {
            particle.position[0] += particle.velocity[0] * kTimeStep;
        }
        g_sink = particles[kCount / 2].position[0];
    });
    const double arraysTime = MeasureMilliseconds([&] {
        for (size_t i = 0; i < kCount; ++i) {
            positionX[i] += velocityX[i] * kTimeStep;
        }
        g_sink = positionX[kCount / 2];
    });

    report.push_back({"Data layout", "array of structures", "2M particles", structuresTime});
    report.push_back({"Data layout", "structure of arrays", "2M particles", arraysTime});
}
