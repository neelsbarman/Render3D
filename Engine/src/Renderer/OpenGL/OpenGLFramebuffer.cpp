#include "Renderer/OpenGL/OpenGLResources.h"

#include <stdexcept>

namespace RenderCore {

namespace {

uint64_t EstimateBytes(const FramebufferSettings& settings) {
    const uint64_t colorBytes = settings.format == ColorFormat::RGBA16F ? 8 : 4;
    const uint64_t depthBytes = settings.hasDepth ? 4 : 0;
    return static_cast<uint64_t>(settings.width) * settings.height * (colorBytes + depthBytes);
}

} // namespace

OpenGLFramebuffer::OpenGLFramebuffer(ResourceTracker& tracker, const FramebufferSettings& settings)
    : m_tracked(tracker, ResourceType::Framebuffer, EstimateBytes(settings)), m_settings(settings) {
    const bool isHdr = settings.format == ColorFormat::RGBA16F;

    glGenTextures(1, &m_colorTexture);
    glBindTexture(GL_TEXTURE_2D, m_colorTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, isHdr ? GL_RGBA16F : GL_RGBA8, settings.width, settings.height, 0,
                 GL_RGBA, isHdr ? GL_FLOAT : GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &m_framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_colorTexture, 0);

    if (settings.hasDepth) {
        glGenRenderbuffers(1, &m_depthBuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, m_depthBuffer);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, settings.width, settings.height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_depthBuffer);
    }

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        Release();
        throw std::runtime_error("OpenGL framebuffer is incomplete, status " + std::to_string(status));
    }
}

OpenGLFramebuffer::~OpenGLFramebuffer() {
    Release();
}

void OpenGLFramebuffer::Release() {
    glDeleteFramebuffers(1, &m_framebuffer);
    glDeleteTextures(1, &m_colorTexture);
    if (m_depthBuffer != 0) {
        glDeleteRenderbuffers(1, &m_depthBuffer);
    }
}

} // namespace RenderCore
