#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace RenderCore {

// RGBA image with 8 bits per channel. The first row is the top of the image.
struct Image {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> pixels;
};

// Both throw std::runtime_error if the file cannot be read or written.
Image LoadImageFile(const std::filesystem::path& path);
void SavePng(const Image& image, const std::filesystem::path& path);

} // namespace RenderCore
