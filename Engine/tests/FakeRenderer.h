#pragma once

#include "RenderCore/Renderer/IRenderer.h"

namespace RenderCore {

// Renderer without a GPU. It hands out empty resources and records what was drawn, so the
// scene code can be tested on machines without a graphics card.
class FakeRenderer : public IRenderer {
public:
    struct Draw {
        ObjectConstants object;
        RenderState state;
        uint32_t indexCount = 0;
    };

    void Initialize(Window&, bool) override {}
    void Shutdown() override {}

    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const std::vector<Vertex>& vertices) override {
        return std::make_shared<FakeVertexBuffer>(static_cast<uint32_t>(vertices.size()));
    }
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const std::vector<uint32_t>& indices) override {
        return std::make_shared<FakeIndexBuffer>(static_cast<uint32_t>(indices.size()));
    }
    std::shared_ptr<Shader> CreateShader(const ShaderConfig& config) override {
        ++shadersCreated;
        return std::make_shared<FakeShader>(config.name);
    }
    std::shared_ptr<Texture> CreateTexture(const Image& image, TextureUsage) override {
        ++texturesCreated;
        return std::make_shared<FakeTexture>(image.width, image.height);
    }
    std::shared_ptr<Framebuffer> CreateFramebuffer(const FramebufferSettings& settings) override {
        return std::make_shared<FakeFramebuffer>(settings);
    }

    void BeginFrame() override { draws.clear(); }
    void EndFrame() override {}
    void Present() override {}
    void SetRenderTarget(const Framebuffer*) override {}
    void Clear(const glm::vec4&) override {}
    void SetRenderState(const RenderState& state) override { m_state = state; }
    void SetFrameConstants(const FrameConstants& constants) override { frame = constants; }
    void SetObjectConstants(const ObjectConstants& constants) override { m_object = constants; }
    void BindShader(const Shader&) override {}
    void BindVertexBuffer(const VertexBuffer&) override {}
    void BindIndexBuffer(const IndexBuffer&) override {}
    void BindTexture(TextureSlot, const Texture&) override {}
    void BindTexture(TextureSlot, const Framebuffer&) override {}
    void DrawIndexed(uint32_t indexCount) override { draws.push_back({m_object, m_state, indexCount}); }
    void CopyToWindow(const Framebuffer&) override {}
    void ResizeWindow(int, int) override {}
    Image ReadPixels(const Framebuffer&) override { return {}; }
    std::vector<GpuFrameTime> CollectGpuFrameTimes(bool) override { return {}; }

    GraphicsApi GetApi() const override { return GraphicsApi::OpenGL; }
    const DeviceInfo& GetDeviceInfo() const override { return m_deviceInfo; }
    const ResourceTracker& GetResourceTracker() const override { return m_tracker; }
    uint64_t GetFrameIndex() const override { return 0; }
    uint32_t GetDrawCallCount() const override { return static_cast<uint32_t>(draws.size()); }
    bool UsesZeroToOneDepth() const override { return false; }

    std::vector<Draw> draws;
    FrameConstants frame;
    int shadersCreated = 0;
    int texturesCreated = 0;

private:
    struct FakeVertexBuffer : VertexBuffer {
        explicit FakeVertexBuffer(uint32_t count) : m_count(count) {}
        uint32_t GetVertexCount() const override { return m_count; }
        uint32_t m_count;
    };
    struct FakeIndexBuffer : IndexBuffer {
        explicit FakeIndexBuffer(uint32_t count) : m_count(count) {}
        uint32_t GetIndexCount() const override { return m_count; }
        uint32_t m_count;
    };
    struct FakeShader : Shader {
        explicit FakeShader(std::string name) : m_name(std::move(name)) {}
        const std::string& GetName() const override { return m_name; }
        std::string m_name;
    };
    struct FakeTexture : Texture {
        FakeTexture(int width, int height) : m_width(width), m_height(height) {}
        int GetWidth() const override { return m_width; }
        int GetHeight() const override { return m_height; }
        int m_width;
        int m_height;
    };
    struct FakeFramebuffer : Framebuffer {
        explicit FakeFramebuffer(const FramebufferSettings& settings) : m_settings(settings) {}
        const FramebufferSettings& GetSettings() const override { return m_settings; }
        FramebufferSettings m_settings;
    };

    DeviceInfo m_deviceInfo;
    ResourceTracker m_tracker;
    RenderState m_state;
    ObjectConstants m_object;
};

} // namespace RenderCore
