#include "DirectX11/DirectX11Renderer.h"

#include "RenderCore/Core/Logger.h"
#include "RenderCore/Window/Window.h"

#define GLFW_INCLUDE_NONE
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <thread>

namespace RenderCore {

namespace {

constexpr DXGI_FORMAT kWindowFormat = DXGI_FORMAT_R8G8B8A8_UNORM;

std::string ToNarrowString(const wchar_t* text) {
    const int length = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), length, nullptr, nullptr);
    result.pop_back(); // terminating zero
    return result;
}

std::string VendorName(UINT vendorId) {
    switch (vendorId) {
        case 0x1002: return "AMD";
        case 0x10DE: return "NVIDIA";
        case 0x8086: return "Intel";
        case 0x1414: return "Microsoft";
        default: return "Vendor " + std::to_string(vendorId);
    }
}

} // namespace

DirectX11Renderer::~DirectX11Renderer() {
    Shutdown();
}

void DirectX11Renderer::Initialize(Window& window, bool vsync) {
    m_vsync = vsync;

    CreateDevice();
    CreateSwapChain(glfwGetWin32Window(window.GetHandle()), window.GetWidth(), window.GetHeight());
    CreatePipelineStates();
    ReadDeviceInfo();

    m_frameConstants.emplace(m_tracker, *m_device.Get(), sizeof(FrameConstants));
    m_objectConstants.emplace(m_tracker, *m_device.Get(), sizeof(ObjectConstants));

    // These bindings stay the same for the whole lifetime of the renderer.
    ID3D11Buffer* constantBuffers[] = {m_frameConstants->GetBuffer(), m_objectConstants->GetBuffer()};
    m_context->VSSetConstantBuffers(0, 2, constantBuffers);
    m_context->PSSetConstantBuffers(0, 2, constantBuffers);
    m_context->PSSetSamplers(0, 1, m_repeatSampler.GetAddressOf());
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    Logger::Info("DirectX 11 renderer ready: " + m_deviceInfo.gpuName + ", driver " + m_deviceInfo.driverVersion);
}

void DirectX11Renderer::CreateDevice() {
    CheckResult(CreateDXGIFactory1(IID_PPV_ARGS(&m_factory)), "create the DXGI factory");

    // Adapter 0 in this order is the dedicated GPU if the machine has one.
    CheckResult(m_factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                      IID_PPV_ARGS(&m_adapter)), "find a graphics adapter");

    const D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;
    CheckResult(D3D11CreateDevice(m_adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, &featureLevel, 1,
                                  D3D11_SDK_VERSION, &m_device, nullptr, &m_context), "create the device");

    // Tearing support is what allows more frames than the display refresh rate.
    BOOL tearing = FALSE;
    if (SUCCEEDED(m_factory->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &tearing, sizeof(tearing)))) {
        m_allowTearing = tearing == TRUE;
    }
}

void DirectX11Renderer::CreateSwapChain(HWND window, int width, int height) {
    DXGI_SWAP_CHAIN_DESC1 description{};
    description.Width = static_cast<UINT>(width);
    description.Height = static_cast<UINT>(height);
    description.Format = kWindowFormat;
    description.SampleDesc.Count = 1;
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.BufferCount = 2;
    description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    description.Flags = m_allowTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;

    CheckResult(m_factory->CreateSwapChainForHwnd(m_device.Get(), window, &description, nullptr, nullptr,
                                                  &m_swapChain), "create the swap chain");
    m_factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER);

    m_windowWidth = width;
    m_windowHeight = height;
    CreateWindowRenderTarget();
}

void DirectX11Renderer::CreateWindowRenderTarget() {
    CheckResult(m_swapChain->GetBuffer(0, IID_PPV_ARGS(&m_backBuffer)), "get the back buffer");
    CheckResult(m_device->CreateRenderTargetView(m_backBuffer.Get(), nullptr, &m_windowRenderTarget),
                "create the window render target");
}

void DirectX11Renderer::CreatePipelineStates() {
    D3D11_RASTERIZER_DESC rasterizer{};
    rasterizer.FillMode = D3D11_FILL_SOLID;
    rasterizer.CullMode = D3D11_CULL_BACK;
    rasterizer.FrontCounterClockwise = TRUE; // same winding order as OpenGL
    rasterizer.DepthClipEnable = TRUE;
    CheckResult(m_device->CreateRasterizerState(&rasterizer, &m_cullBackState), "create a rasterizer state");
    rasterizer.CullMode = D3D11_CULL_NONE;
    CheckResult(m_device->CreateRasterizerState(&rasterizer, &m_cullNoneState), "create a rasterizer state");

    D3D11_DEPTH_STENCIL_DESC depth{};
    depth.DepthEnable = TRUE;
    depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depth.DepthFunc = D3D11_COMPARISON_LESS;
    CheckResult(m_device->CreateDepthStencilState(&depth, &m_depthWriteState), "create a depth state");
    depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    CheckResult(m_device->CreateDepthStencilState(&depth, &m_depthReadOnlyState), "create a depth state");
    depth.DepthEnable = FALSE;
    CheckResult(m_device->CreateDepthStencilState(&depth, &m_depthDisabledState), "create a depth state");

    D3D11_BLEND_DESC blend{};
    blend.RenderTarget[0].BlendEnable = TRUE;
    blend.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blend.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blend.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blend.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_SRC_ALPHA;
    blend.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    blend.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    CheckResult(m_device->CreateBlendState(&blend, &m_alphaBlendState), "create a blend state");

    D3D11_SAMPLER_DESC sampler{};
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    sampler.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    sampler.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sampler.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampler.MaxLOD = D3D11_FLOAT32_MAX;
    CheckResult(m_device->CreateSamplerState(&sampler, &m_repeatSampler), "create a sampler");
}

void DirectX11Renderer::ReadDeviceInfo() {
    DXGI_ADAPTER_DESC1 description{};
    CheckResult(m_adapter->GetDesc1(&description), "read the adapter description");

    m_deviceInfo.gpuName = ToNarrowString(description.Description);
    m_deviceInfo.vendor = VendorName(description.VendorId);
    m_deviceInfo.apiVersion = "DirectX 11.0";

    LARGE_INTEGER version{};
    if (SUCCEEDED(m_adapter->CheckInterfaceSupport(__uuidof(IDXGIDevice), &version))) {
        m_deviceInfo.driverVersion =
            std::to_string(HIWORD(version.HighPart)) + "." + std::to_string(LOWORD(version.HighPart)) + "." +
            std::to_string(HIWORD(version.LowPart)) + "." + std::to_string(LOWORD(version.LowPart));
    } else {
        m_deviceInfo.driverVersion = "unknown";
    }
}

void DirectX11Renderer::Shutdown() {
    if (!m_device) {
        return;
    }

    m_frameConstants.reset();
    m_objectConstants.reset();
    if (m_tracker.GetTotalCount() > 0) {
        Logger::Warning("Resources still alive at shutdown: " + m_tracker.Describe());
    }

    m_pendingQueries.clear();
    m_freeQueries.clear();
    m_context->ClearState();
    m_context->Flush();

    m_repeatSampler.Reset();
    m_alphaBlendState.Reset();
    m_depthDisabledState.Reset();
    m_depthReadOnlyState.Reset();
    m_depthWriteState.Reset();
    m_cullNoneState.Reset();
    m_cullBackState.Reset();
    m_windowRenderTarget.Reset();
    m_backBuffer.Reset();
    m_swapChain.Reset();
    m_context.Reset();
    m_device.Reset();
    m_adapter.Reset();
    m_factory.Reset();
}

std::shared_ptr<VertexBuffer> DirectX11Renderer::CreateVertexBuffer(const std::vector<Vertex>& vertices) {
    if (vertices.empty()) {
        throw std::runtime_error("Cannot create an empty vertex buffer");
    }
    return std::make_shared<DirectX11VertexBuffer>(m_tracker, *m_device.Get(), vertices);
}

std::shared_ptr<IndexBuffer> DirectX11Renderer::CreateIndexBuffer(const std::vector<uint32_t>& indices) {
    if (indices.empty()) {
        throw std::runtime_error("Cannot create an empty index buffer");
    }
    return std::make_shared<DirectX11IndexBuffer>(m_tracker, *m_device.Get(), indices);
}

std::shared_ptr<Shader> DirectX11Renderer::CreateShader(const ShaderConfig& config) {
    return std::make_shared<DirectX11Shader>(m_tracker, *m_device.Get(), config);
}

std::shared_ptr<Texture> DirectX11Renderer::CreateTexture(const Image& image, TextureUsage usage) {
    return std::make_shared<DirectX11Texture>(m_tracker, *m_device.Get(), *m_context.Get(), image, usage);
}

std::shared_ptr<Framebuffer> DirectX11Renderer::CreateFramebuffer(const FramebufferSettings& settings) {
    return std::make_shared<DirectX11Framebuffer>(m_tracker, *m_device.Get(), settings);
}

void DirectX11Renderer::BeginFrame() {
    ++m_frameIndex;
    m_drawCalls = 0;

    TimerQuery query;
    if (m_freeQueries.empty()) {
        const D3D11_QUERY_DESC disjoint{D3D11_QUERY_TIMESTAMP_DISJOINT, 0};
        const D3D11_QUERY_DESC timestamp{D3D11_QUERY_TIMESTAMP, 0};
        CheckResult(m_device->CreateQuery(&disjoint, &query.disjoint), "create a query");
        CheckResult(m_device->CreateQuery(&timestamp, &query.begin), "create a query");
        CheckResult(m_device->CreateQuery(&timestamp, &query.end), "create a query");
    } else {
        query = m_freeQueries.back();
        m_freeQueries.pop_back();
    }
    query.frameIndex = m_frameIndex;
    m_context->Begin(query.disjoint.Get());
    m_context->End(query.begin.Get()); // timestamps only have an "End"
    m_pendingQueries.push_back(query);
}

void DirectX11Renderer::EndFrame() {
    const TimerQuery& query = m_pendingQueries.back();
    m_context->End(query.end.Get());
    m_context->End(query.disjoint.Get());
}

void DirectX11Renderer::Present() {
    const UINT flags = (!m_vsync && m_allowTearing) ? DXGI_PRESENT_ALLOW_TEARING : 0;
    CheckResult(m_swapChain->Present(m_vsync ? 1 : 0, flags), "present the frame");
}

void DirectX11Renderer::SetRenderTarget(const Framebuffer* framebuffer) {
    // A texture cannot be read and rendered to at the same time, so unbind it first.
    ID3D11ShaderResourceView* noTextures[3] = {};
    m_context->PSSetShaderResources(0, 3, noTextures);

    int width = m_windowWidth;
    int height = m_windowHeight;
    if (framebuffer) {
        const auto& target = static_cast<const DirectX11Framebuffer&>(*framebuffer);
        m_currentRenderTarget = target.GetRenderTarget();
        m_currentDepthView = target.GetDepthView();
        width = target.GetSettings().width;
        height = target.GetSettings().height;
    } else {
        m_currentRenderTarget = m_windowRenderTarget.Get();
        m_currentDepthView = nullptr;
    }
    m_context->OMSetRenderTargets(1, &m_currentRenderTarget, m_currentDepthView);

    D3D11_VIEWPORT viewport{};
    viewport.Width = static_cast<float>(width);
    viewport.Height = static_cast<float>(height);
    viewport.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &viewport);
}

void DirectX11Renderer::Clear(const glm::vec4& color) {
    m_context->ClearRenderTargetView(m_currentRenderTarget, &color.x);
    if (m_currentDepthView) {
        m_context->ClearDepthStencilView(m_currentDepthView, D3D11_CLEAR_DEPTH, 1.0f, 0);
    }
}

void DirectX11Renderer::SetRenderState(const RenderState& state) {
    ID3D11DepthStencilState* depthState = m_depthDisabledState.Get();
    if (state.depthTest) {
        depthState = state.blending ? m_depthReadOnlyState.Get() : m_depthWriteState.Get();
    }
    m_context->OMSetDepthStencilState(depthState, 0);
    m_context->OMSetBlendState(state.blending ? m_alphaBlendState.Get() : nullptr, nullptr, 0xFFFFFFFF);
    m_context->RSSetState(state.cullBackFaces ? m_cullBackState.Get() : m_cullNoneState.Get());
}

void DirectX11Renderer::SetFrameConstants(const FrameConstants& constants) {
    m_frameConstants->Update(*m_context.Get(), &constants);
}

void DirectX11Renderer::SetObjectConstants(const ObjectConstants& constants) {
    m_objectConstants->Update(*m_context.Get(), &constants);
}

void DirectX11Renderer::BindShader(const Shader& shader) {
    static_cast<const DirectX11Shader&>(shader).Bind(*m_context.Get());
}

void DirectX11Renderer::BindVertexBuffer(const VertexBuffer& buffer) {
    ID3D11Buffer* handle = static_cast<const DirectX11VertexBuffer&>(buffer).GetBuffer();
    const UINT stride = sizeof(Vertex);
    const UINT offset = 0;
    m_context->IASetVertexBuffers(0, 1, &handle, &stride, &offset);
}

void DirectX11Renderer::BindIndexBuffer(const IndexBuffer& buffer) {
    m_context->IASetIndexBuffer(static_cast<const DirectX11IndexBuffer&>(buffer).GetBuffer(),
                                DXGI_FORMAT_R32_UINT, 0);
}

void DirectX11Renderer::BindTexture(TextureSlot slot, const Texture& texture) {
    ID3D11ShaderResourceView* view = static_cast<const DirectX11Texture&>(texture).GetView();
    m_context->PSSetShaderResources(static_cast<UINT>(slot), 1, &view);
}

void DirectX11Renderer::BindTexture(TextureSlot slot, const Framebuffer& framebuffer) {
    ID3D11ShaderResourceView* view = static_cast<const DirectX11Framebuffer&>(framebuffer).GetColorView();
    m_context->PSSetShaderResources(static_cast<UINT>(slot), 1, &view);
}

void DirectX11Renderer::DrawIndexed(uint32_t indexCount) {
    m_context->DrawIndexed(indexCount, 0, 0);
    ++m_drawCalls;
}

void DirectX11Renderer::CopyToWindow(const Framebuffer& framebuffer) {
    const auto& source = static_cast<const DirectX11Framebuffer&>(framebuffer);

    D3D11_BOX area{};
    area.right = static_cast<UINT>(std::min(source.GetSettings().width, m_windowWidth));
    area.bottom = static_cast<UINT>(std::min(source.GetSettings().height, m_windowHeight));
    area.back = 1;

    m_context->OMSetRenderTargets(0, nullptr, nullptr);
    m_context->CopySubresourceRegion(m_backBuffer.Get(), 0, 0, 0, 0, source.GetColorTexture(), 0, &area);
}

void DirectX11Renderer::ResizeWindow(int width, int height) {
    // The swap chain can only be resized when nothing references its buffers.
    m_context->OMSetRenderTargets(0, nullptr, nullptr);
    m_windowRenderTarget.Reset();
    m_backBuffer.Reset();

    CheckResult(m_swapChain->ResizeBuffers(0, static_cast<UINT>(width), static_cast<UINT>(height),
                                           DXGI_FORMAT_UNKNOWN,
                                           m_allowTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0),
                "resize the swap chain");
    m_windowWidth = width;
    m_windowHeight = height;
    CreateWindowRenderTarget();
}

Image DirectX11Renderer::ReadPixels(const Framebuffer& framebuffer) {
    const auto& source = static_cast<const DirectX11Framebuffer&>(framebuffer);

    // The CPU cannot read a render target directly, so copy it to a staging texture.
    D3D11_TEXTURE2D_DESC description{};
    source.GetColorTexture()->GetDesc(&description);
    description.Usage = D3D11_USAGE_STAGING;
    description.BindFlags = 0;
    description.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

    ComPtr<ID3D11Texture2D> staging;
    CheckResult(m_device->CreateTexture2D(&description, nullptr, &staging), "create a staging texture");
    m_context->CopyResource(staging.Get(), source.GetColorTexture());

    D3D11_MAPPED_SUBRESOURCE mapped{};
    CheckResult(m_context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped), "read the framebuffer");

    Image image;
    image.width = source.GetSettings().width;
    image.height = source.GetSettings().height;
    const size_t rowSize = static_cast<size_t>(image.width) * 4;
    image.pixels.resize(rowSize * image.height);
    for (int row = 0; row < image.height; ++row) {
        // The GPU may pad rows, so copy them one at a time.
        std::memcpy(image.pixels.data() + row * rowSize,
                    static_cast<const uint8_t*>(mapped.pData) + static_cast<size_t>(row) * mapped.RowPitch, rowSize);
    }
    m_context->Unmap(staging.Get(), 0);
    return image;
}

std::vector<GpuFrameTime> DirectX11Renderer::CollectGpuFrameTimes(bool waitForAll) {
    std::vector<GpuFrameTime> results;

    while (!m_pendingQueries.empty()) {
        const TimerQuery query = m_pendingQueries.front();

        // The disjoint query ends last, so once it is ready the timestamps are too.
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT clock{};
        HRESULT status = m_context->GetData(query.disjoint.Get(), &clock, sizeof(clock), 0);
        while (status == S_FALSE && waitForAll) {
            std::this_thread::yield();
            status = m_context->GetData(query.disjoint.Get(), &clock, sizeof(clock), 0);
        }
        CheckResult(status, "read a timer query");
        if (status == S_FALSE) {
            break;
        }

        UINT64 begin = 0;
        UINT64 end = 0;
        const bool hasTimes = m_context->GetData(query.begin.Get(), &begin, sizeof(begin), 0) == S_OK &&
                              m_context->GetData(query.end.Get(), &end, sizeof(end), 0) == S_OK;
        if (hasTimes && !clock.Disjoint && clock.Frequency > 0) {
            const double milliseconds = static_cast<double>(end - begin) * 1000.0 / static_cast<double>(clock.Frequency);
            results.push_back({query.frameIndex, milliseconds});
        }

        m_pendingQueries.pop_front();
        m_freeQueries.push_back(query);
    }
    return results;
}

} // namespace RenderCore
