#include "PerfLab.h"

#include <random>

std::vector<float> CreateRandomMatrix(int size, unsigned seed) {
    std::mt19937 generator(seed);
    std::uniform_real_distribution<float> distribution(-1.0f, 1.0f);
    std::vector<float> matrix(static_cast<size_t>(size) * size);
    for (float& value : matrix) {
        value = distribution(generator);
    }
    return matrix;
}

// Textbook algorithm: row of A times column of B. Walking down a column of B touches a new
// cache line for every element.
void MultiplyBasic(const std::vector<float>& a, const std::vector<float>& b, std::vector<float>& result, int size) {
    for (int row = 0; row < size; ++row) {
        for (int column = 0; column < size; ++column) {
            float sum = 0.0f;
            for (int k = 0; k < size; ++k) {
                sum += a[row * size + k] * b[k * size + column];
            }
            result[row * size + column] = sum;
        }
    }
}

// Works on small blocks that stay in the cache until they are no longer needed, and walks
// along the rows of B inside a block.
void MultiplyBlocked(const std::vector<float>& a, const std::vector<float>& b, std::vector<float>& result, int size) {
    constexpr int kBlockSize = 64;
    std::fill(result.begin(), result.end(), 0.0f);

    for (int blockRow = 0; blockRow < size; blockRow += kBlockSize) {
        for (int blockK = 0; blockK < size; blockK += kBlockSize) {
            for (int blockColumn = 0; blockColumn < size; blockColumn += kBlockSize) {
                const int rowEnd = std::min(blockRow + kBlockSize, size);
                const int kEnd = std::min(blockK + kBlockSize, size);
                const int columnEnd = std::min(blockColumn + kBlockSize, size);

                for (int row = blockRow; row < rowEnd; ++row) {
                    for (int k = blockK; k < kEnd; ++k) {
                        const float factor = a[row * size + k];
                        for (int column = blockColumn; column < columnEnd; ++column) {
                            result[row * size + column] += factor * b[k * size + column];
                        }
                    }
                }
            }
        }
    }
}

void RunMatrixMultiplication(Report& report) {
    for (const int size : {128, 256, 512, 1024}) {
        const std::vector<float> a = CreateRandomMatrix(size, 1);
        const std::vector<float> b = CreateRandomMatrix(size, 2);
        std::vector<float> result(a.size());

        const std::string label = std::to_string(size) + "x" + std::to_string(size);
        const int repetitions = size >= 1024 ? 3 : 5;
        report.push_back({"Matrix multiplication", "basic", label, MeasureMilliseconds([&] {
            MultiplyBasic(a, b, result, size);
            g_sink = result[0];
        }, repetitions)});
        report.push_back({"Matrix multiplication", "cache-blocked", label, MeasureMilliseconds([&] {
            MultiplyBlocked(a, b, result, size);
            g_sink = result[0];
        }, repetitions)});
    }
}
