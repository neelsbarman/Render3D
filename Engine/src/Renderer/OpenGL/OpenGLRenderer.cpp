#include "Renderer/OpenGL/OpenGLRenderer.h"

#include "RenderCore/Core/Logger.h"
#include "RenderCore/Window/Window.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <stdexcept>

namespace RenderCore {

namespace {

constexpr GLuint kFrameConstantsBinding = 0;
constexpr GLuint kObjectConstantsBinding = 1;

void APIENTRY OnOpenGLMessage(GLenum, GLenum type, GLuint, GLenum severity, GLsizei,
                              const GLchar* message, const void*) {
    if (type == GL_DEBUG_TYPE_ERROR) {
        Logger::Error(std::string("OpenGL: ") + message);
    } else if (severity == GL_DEBUG_SEVERITY_HIGH) {
        Logger::Warning(std::string("OpenGL: ") + message);
    }
}

std::string GetGLString(GLenum name) {
    const GLubyte* text = glGetString(name);
    return text ? reinterpret_cast<const char*>(text) : "unknown";
}

void SetCapability(GLenum capability, bool enabled) {
    if (enabled) {
        glEnable(capability);
    } else {
        glDisable(capability);
    }
}

} // namespace

OpenGLRenderer::~OpenGLRenderer() {
    Shutdown();
}

void OpenGLRenderer::Initialize(Window& window, bool vsync) {
    m_window = window.GetHandle();
    glfwMakeContextCurrent(m_window);

    const int version = gladLoadGL(glfwGetProcAddress);
    if (version == 0) {
        m_window = nullptr;
        throw std::runtime_error("Failed to load the OpenGL functions");
    }
    glfwSwapInterval(vsync ? 1 : 0);

    // Lets the driver report invalid calls instead of silently ignoring them.
    glEnable(GL_DEBUG_OUTPUT);
    glDebugMessageCallback(OnOpenGLMessage, nullptr);

    m_deviceInfo.gpuName = GetGLString(GL_RENDERER);
    m_deviceInfo.vendor = GetGLString(GL_VENDOR);
    m_deviceInfo.driverVersion = GetGLString(GL_VERSION);
    m_deviceInfo.apiVersion = "OpenGL " + std::to_string(GLAD_VERSION_MAJOR(version)) + "." +
                              std::to_string(GLAD_VERSION_MINOR(version));

    glFrontFace(GL_CCW);
    glCullFace(GL_BACK);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    m_frameConstants.emplace(m_tracker, kFrameConstantsBinding, sizeof(FrameConstants));
    m_objectConstants.emplace(m_tracker, kObjectConstantsBinding, sizeof(ObjectConstants));

    m_windowWidth = window.GetWidth();
    m_windowHeight = window.GetHeight();

    Logger::Info("OpenGL renderer ready: " + m_deviceInfo.gpuName + ", driver " + m_deviceInfo.driverVersion);
}

void OpenGLRenderer::Shutdown() {
    if (!m_window) {
        return;
    }

    glFinish();
    m_freeQueries.insert(m_freeQueries.end(), m_pendingQueries.begin(), m_pendingQueries.end());
    for (const TimerQuery& query : m_freeQueries) {
        glDeleteQueries(1, &query.begin);
        glDeleteQueries(1, &query.end);
    }
    m_pendingQueries.clear();
    m_freeQueries.clear();
    m_frameConstants.reset();
    m_objectConstants.reset();

    if (m_tracker.GetTotalCount() > 0) {
        Logger::Warning("Resources still alive at shutdown: " + m_tracker.Describe());
    }

    glfwMakeContextCurrent(nullptr);
    m_window = nullptr;
}

std::shared_ptr<VertexBuffer> OpenGLRenderer::CreateVertexBuffer(const std::vector<Vertex>& vertices) {
    if (vertices.empty()) {
        throw std::runtime_error("Cannot create an empty vertex buffer");
    }
    return std::make_shared<OpenGLVertexBuffer>(m_tracker, vertices);
}

std::shared_ptr<IndexBuffer> OpenGLRenderer::CreateIndexBuffer(const std::vector<uint32_t>& indices) {
    if (indices.empty()) {
        throw std::runtime_error("Cannot create an empty index buffer");
    }
    return std::make_shared<OpenGLIndexBuffer>(m_tracker, indices);
}

std::shared_ptr<Shader> OpenGLRenderer::CreateShader(const ShaderConfig& config) {
    return std::make_shared<OpenGLShader>(m_tracker, config);
}

std::shared_ptr<Texture> OpenGLRenderer::CreateTexture(const Image& image, TextureUsage usage) {
    return std::make_shared<OpenGLTexture>(m_tracker, image, usage);
}

std::shared_ptr<Framebuffer> OpenGLRenderer::CreateFramebuffer(const FramebufferSettings& settings) {
    return std::make_shared<OpenGLFramebuffer>(m_tracker, settings);
}

void OpenGLRenderer::BeginFrame() {
    ++m_frameIndex;
    m_drawCalls = 0;

    TimerQuery query;
    if (m_freeQueries.empty()) {
        glGenQueries(1, &query.begin);
        glGenQueries(1, &query.end);
    } else {
        query = m_freeQueries.back();
        m_freeQueries.pop_back();
    }
    query.frameIndex = m_frameIndex;
    glQueryCounter(query.begin, GL_TIMESTAMP);
    m_pendingQueries.push_back(query);
}

void OpenGLRenderer::EndFrame() {
    glQueryCounter(m_pendingQueries.back().end, GL_TIMESTAMP);
}

void OpenGLRenderer::Present() {
    glfwSwapBuffers(m_window);
}

void OpenGLRenderer::SetRenderTarget(const Framebuffer* framebuffer) {
    if (framebuffer) {
        const auto& target = static_cast<const OpenGLFramebuffer&>(*framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, target.GetHandle());
        glViewport(0, 0, target.GetSettings().width, target.GetSettings().height);
    } else {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, m_windowWidth, m_windowHeight);
    }
}

void OpenGLRenderer::Clear(const glm::vec4& color) {
    glDepthMask(GL_TRUE); // clearing depth needs depth writes enabled
    glClearColor(color.r, color.g, color.b, color.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void OpenGLRenderer::SetRenderState(const RenderState& state) {
    SetCapability(GL_DEPTH_TEST, state.depthTest);
    SetCapability(GL_BLEND, state.blending);
    SetCapability(GL_CULL_FACE, state.cullBackFaces);
    glDepthMask(state.blending ? GL_FALSE : GL_TRUE);
}

void OpenGLRenderer::SetFrameConstants(const FrameConstants& constants) {
    m_frameConstants->Update(&constants);
}

void OpenGLRenderer::SetObjectConstants(const ObjectConstants& constants) {
    m_objectConstants->Update(&constants);
}

void OpenGLRenderer::BindShader(const Shader& shader) {
    glUseProgram(static_cast<const OpenGLShader&>(shader).GetProgram());
}

void OpenGLRenderer::BindVertexBuffer(const VertexBuffer& buffer) {
    glBindVertexArray(static_cast<const OpenGLVertexBuffer&>(buffer).GetVertexArray());
}

void OpenGLRenderer::BindIndexBuffer(const IndexBuffer& buffer) {
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, static_cast<const OpenGLIndexBuffer&>(buffer).GetHandle());
}

void OpenGLRenderer::BindTexture(TextureSlot slot, const Texture& texture) {
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(slot));
    glBindTexture(GL_TEXTURE_2D, static_cast<const OpenGLTexture&>(texture).GetHandle());
}

void OpenGLRenderer::BindTexture(TextureSlot slot, const Framebuffer& framebuffer) {
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(slot));
    glBindTexture(GL_TEXTURE_2D, static_cast<const OpenGLFramebuffer&>(framebuffer).GetColorTexture());
}

void OpenGLRenderer::DrawIndexed(uint32_t indexCount) {
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indexCount), GL_UNSIGNED_INT, nullptr);
    ++m_drawCalls;
}

void OpenGLRenderer::CopyToWindow(const Framebuffer& framebuffer) {
    const auto& source = static_cast<const OpenGLFramebuffer&>(framebuffer);
    const int width = std::min(source.GetSettings().width, m_windowWidth);
    const int height = std::min(source.GetSettings().height, m_windowHeight);

    glBindFramebuffer(GL_READ_FRAMEBUFFER, source.GetHandle());
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void OpenGLRenderer::ResizeWindow(int width, int height) {
    m_windowWidth = width;
    m_windowHeight = height;
}

Image OpenGLRenderer::ReadPixels(const Framebuffer& framebuffer) {
    const auto& source = static_cast<const OpenGLFramebuffer&>(framebuffer);

    Image image;
    image.width = source.GetSettings().width;
    image.height = source.GetSettings().height;
    const size_t rowSize = static_cast<size_t>(image.width) * 4;
    image.pixels.resize(rowSize * image.height);

    glBindFramebuffer(GL_READ_FRAMEBUFFER, source.GetHandle());
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, image.width, image.height, GL_RGBA, GL_UNSIGNED_BYTE, image.pixels.data());
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);

    // OpenGL returns the bottom row first.
    for (int top = 0, bottom = image.height - 1; top < bottom; ++top, --bottom) {
        std::swap_ranges(image.pixels.begin() + top * rowSize, image.pixels.begin() + (top + 1) * rowSize,
                         image.pixels.begin() + bottom * rowSize);
    }
    return image;
}

std::vector<GpuFrameTime> OpenGLRenderer::CollectGpuFrameTimes(bool waitForAll) {
    std::vector<GpuFrameTime> results;

    while (!m_pendingQueries.empty()) {
        const TimerQuery query = m_pendingQueries.front();

        if (!waitForAll) {
            GLint available = GL_FALSE;
            glGetQueryObjectiv(query.end, GL_QUERY_RESULT_AVAILABLE, &available);
            if (!available) {
                break;
            }
        }

        GLuint64 begin = 0;
        GLuint64 end = 0;
        glGetQueryObjectui64v(query.begin, GL_QUERY_RESULT, &begin);
        glGetQueryObjectui64v(query.end, GL_QUERY_RESULT, &end);
        results.push_back({query.frameIndex, static_cast<double>(end - begin) / 1'000'000.0});

        m_pendingQueries.pop_front();
        m_freeQueries.push_back(query);
    }
    return results;
}

} // namespace RenderCore
