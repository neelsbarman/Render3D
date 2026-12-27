#pragma once

#include "RenderCore/Assets/Image.h"
#include "RenderCore/Renderer/Buffer.h"
#include "RenderCore/Renderer/Framebuffer.h"
#include "RenderCore/Renderer/ResourceTracker.h"
#include "RenderCore/Renderer/Shader.h"
#include "RenderCore/Renderer/Texture.h"

#include <glad/gl.h>

#include <vector>

// OpenGL versions of the GPU resources. Each class owns its OpenGL objects and
// deletes them in the destructor.

namespace RenderCore {

class OpenGLVertexBuffer : public VertexBuffer {
public:
    OpenGLVertexBuffer(ResourceTracker& tracker, const std::vector<Vertex>& vertices);
    ~OpenGLVertexBuffer() override;

    uint32_t GetVertexCount() const override { return m_vertexCount; }
    GLuint GetVertexArray() const { return m_vertexArray; }

private:
    TrackedResource m_tracked;
    GLuint m_vertexArray = 0; // remembers the vertex layout
    GLuint m_buffer = 0;
    uint32_t m_vertexCount = 0;
};

class OpenGLIndexBuffer : public IndexBuffer {
public:
    OpenGLIndexBuffer(ResourceTracker& tracker, const std::vector<uint32_t>& indices);
    ~OpenGLIndexBuffer() override;

    uint32_t GetIndexCount() const override { return m_indexCount; }
    GLuint GetHandle() const { return m_buffer; }

private:
    TrackedResource m_tracked;
    GLuint m_buffer = 0;
    uint32_t m_indexCount = 0;
};

// Buffer behind a `layout(std140) uniform` block.
class OpenGLUniformBuffer {
public:
    OpenGLUniformBuffer(ResourceTracker& tracker, GLuint binding, size_t size);
    ~OpenGLUniformBuffer();

    void Update(const void* data);

private:
    TrackedResource m_tracked;
    GLuint m_buffer = 0;
    size_t m_size = 0;
};

class OpenGLShader : public Shader {
public:
    OpenGLShader(ResourceTracker& tracker, const ShaderConfig& config);
    ~OpenGLShader() override;

    const std::string& GetName() const override { return m_name; }
    GLuint GetProgram() const { return m_program; }

private:
    TrackedResource m_tracked;
    std::string m_name;
    GLuint m_program = 0;
};

class OpenGLTexture : public Texture {
public:
    OpenGLTexture(ResourceTracker& tracker, const Image& image, TextureUsage usage);
    ~OpenGLTexture() override;

    int GetWidth() const override { return m_width; }
    int GetHeight() const override { return m_height; }
    GLuint GetHandle() const { return m_texture; }

private:
    TrackedResource m_tracked;
    GLuint m_texture = 0;
    int m_width = 0;
    int m_height = 0;
};

class OpenGLFramebuffer : public Framebuffer {
public:
    OpenGLFramebuffer(ResourceTracker& tracker, const FramebufferSettings& settings);
    ~OpenGLFramebuffer() override;

    const FramebufferSettings& GetSettings() const override { return m_settings; }
    GLuint GetHandle() const { return m_framebuffer; }
    GLuint GetColorTexture() const { return m_colorTexture; }

private:
    void Release();

    TrackedResource m_tracked;
    FramebufferSettings m_settings;
    GLuint m_framebuffer = 0;
    GLuint m_colorTexture = 0;
    GLuint m_depthBuffer = 0;
};

} // namespace RenderCore
