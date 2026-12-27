#include "Renderer/OpenGL/OpenGLResources.h"

namespace RenderCore {

namespace {

// The mipmap chain adds one third to the size of the base image.
uint64_t EstimateBytes(const Image& image) {
    return static_cast<uint64_t>(image.width) * image.height * 4 * 4 / 3;
}

} // namespace

OpenGLTexture::OpenGLTexture(ResourceTracker& tracker, const Image& image, TextureUsage usage)
    : m_tracked(tracker, ResourceType::Texture, EstimateBytes(image)),
      m_width(image.width), m_height(image.height) {
    const GLint internalFormat = (usage == TextureUsage::Color) ? GL_SRGB8_ALPHA8 : GL_RGBA8;

    glGenTextures(1, &m_texture);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, image.width, image.height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, image.pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
}

OpenGLTexture::~OpenGLTexture() {
    glDeleteTextures(1, &m_texture);
}

} // namespace RenderCore
