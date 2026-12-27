#include "RenderCore/Assets/Image.h"

#include <memory>
#include <stdexcept>

#ifdef _MSC_VER
#pragma warning(push, 0)
#pragma warning(disable : 4996)
#endif
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#ifdef _MSC_VER
#pragma warning(pop)
#endif

namespace RenderCore {

Image LoadImageFile(const std::filesystem::path& path) {
    Image image;
    int channels = 0;
    const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load(path.string().c_str(), &image.width, &image.height, &channels, 4), stbi_image_free);
    if (!pixels) {
        throw std::runtime_error("Cannot load image " + path.string() + ": " + stbi_failure_reason());
    }

    image.pixels.assign(pixels.get(), pixels.get() + static_cast<size_t>(image.width) * image.height * 4);
    return image;
}

void SavePng(const Image& image, const std::filesystem::path& path) {
    const int written = stbi_write_png(path.string().c_str(), image.width, image.height, 4,
                                       image.pixels.data(), image.width * 4);
    if (written == 0) {
        throw std::runtime_error("Cannot write image " + path.string());
    }
}

} // namespace RenderCore
