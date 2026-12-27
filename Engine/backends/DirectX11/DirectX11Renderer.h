#pragma once

#include "DirectX11/DirectX11Resources.h"
#include "RenderCore/Renderer/IRenderer.h"

#include <dxgi1_6.h>

#include <deque>
#include <optional>

namespace RenderCore {

class DirectX11Renderer : public IRenderer {
public:
    DirectX11Renderer() = default;
    ~DirectX11Renderer() override;

    void Initialize(Window& window, bool vsync) override;
    void Shutdown() override;

    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const std::vector<Vertex>& vertices) override;
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const std::vector<uint32_t>& indices) override;
    std::shared_ptr<Shader> CreateShader(const ShaderConfig& config) override;
    std::shared_ptr<Texture> CreateTexture(const Image& image, TextureUsage usage) override;
    std::shared_ptr<Framebuffer> CreateFramebuffer(const FramebufferSettings& settings) override;

    void BeginFrame() override;
    void EndFrame() override;
    void Present() override;

    void SetRenderTarget(const Framebuffer* framebuffer) override;
    void Clear(const glm::vec4& color) override;

    void SetRenderState(const RenderState& state) override;
    void SetFrameConstants(const FrameConstants& constants) override;
    void SetObjectConstants(const ObjectConstants& constants) override;
    void BindShader(const Shader& shader) override;
    void BindVertexBuffer(const VertexBuffer& buffer) override;
    void BindIndexBuffer(const IndexBuffer& buffer) override;
    void BindTexture(TextureSlot slot, const Texture& texture) override;
    void BindTexture(TextureSlot slot, const Framebuffer& framebuffer) override;

    void DrawIndexed(uint32_t indexCount) override;

    void CopyToWindow(const Framebuffer& framebuffer) override;
    void ResizeWindow(int width, int height) override;
    Image ReadPixels(const Framebuffer& framebuffer) override;

    std::vector<GpuFrameTime> CollectGpuFrameTimes(bool waitForAll) override;

    GraphicsApi GetApi() const override { return GraphicsApi::DirectX11; }
    const DeviceInfo& GetDeviceInfo() const override { return m_deviceInfo; }
    const ResourceTracker& GetResourceTracker() const override { return m_tracker; }
    uint64_t GetFrameIndex() const override { return m_frameIndex; }
    uint32_t GetDrawCallCount() const override { return m_drawCalls; }
    bool UsesZeroToOneDepth() const override { return true; }

private:
    // The disjoint query tells us the clock frequency and whether the clock was
    // stable between the two timestamps.
    struct TimerQuery {
        uint64_t frameIndex = 0;
        ComPtr<ID3D11Query> disjoint;
        ComPtr<ID3D11Query> begin;
        ComPtr<ID3D11Query> end;
    };

    void CreateDevice();
    void CreateSwapChain(HWND window, int width, int height);
    void CreateWindowRenderTarget();
    void CreatePipelineStates();
    void ReadDeviceInfo();

    bool m_vsync = true;
    bool m_allowTearing = false;
    int m_windowWidth = 0;
    int m_windowHeight = 0;

    ComPtr<IDXGIFactory6> m_factory;
    ComPtr<IDXGIAdapter1> m_adapter;
    ComPtr<ID3D11Device> m_device;
    ComPtr<ID3D11DeviceContext> m_context;
    ComPtr<IDXGISwapChain1> m_swapChain;
    ComPtr<ID3D11Texture2D> m_backBuffer;
    ComPtr<ID3D11RenderTargetView> m_windowRenderTarget;

    ComPtr<ID3D11RasterizerState> m_cullBackState;
    ComPtr<ID3D11RasterizerState> m_cullNoneState;
    ComPtr<ID3D11DepthStencilState> m_depthWriteState;
    ComPtr<ID3D11DepthStencilState> m_depthReadOnlyState;
    ComPtr<ID3D11DepthStencilState> m_depthDisabledState;
    ComPtr<ID3D11BlendState> m_alphaBlendState;
    ComPtr<ID3D11SamplerState> m_repeatSampler;

    DeviceInfo m_deviceInfo;
    ResourceTracker m_tracker;
    std::optional<DirectX11ConstantBuffer> m_frameConstants;
    std::optional<DirectX11ConstantBuffer> m_objectConstants;

    ID3D11RenderTargetView* m_currentRenderTarget = nullptr;
    ID3D11DepthStencilView* m_currentDepthView = nullptr;

    uint64_t m_frameIndex = 0;
    uint32_t m_drawCalls = 0;
    std::deque<TimerQuery> m_pendingQueries;
    std::vector<TimerQuery> m_freeQueries;
};

} // namespace RenderCore
