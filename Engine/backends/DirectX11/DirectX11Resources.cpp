#include "DirectX11/DirectX11Resources.h"

#include <d3dcompiler.h>

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <stdexcept>

namespace RenderCore {

namespace {

ComPtr<ID3D11Buffer> CreateStaticBuffer(ID3D11Device& device, const void* data, size_t size, UINT bindFlags) {
    D3D11_BUFFER_DESC description{};
    description.ByteWidth = static_cast<UINT>(size);
    description.Usage = D3D11_USAGE_IMMUTABLE;
    description.BindFlags = bindFlags;

    D3D11_SUBRESOURCE_DATA initialData{};
    initialData.pSysMem = data;

    ComPtr<ID3D11Buffer> buffer;
    CheckResult(device.CreateBuffer(&description, &initialData, &buffer), "create a buffer");
    return buffer;
}

ComPtr<ID3DBlob> CompileStage(const std::filesystem::path& path, const char* entryPoint, const char* target) {
    if (!std::filesystem::exists(path)) {
        throw std::runtime_error("Cannot open shader file: " + path.string());
    }

    ComPtr<ID3DBlob> bytecode;
    ComPtr<ID3DBlob> messages;
    const HRESULT result = D3DCompileFromFile(path.c_str(), nullptr, nullptr, entryPoint, target,
                                              D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &bytecode, &messages);
    if (FAILED(result)) {
        const char* message = messages ? static_cast<const char*>(messages->GetBufferPointer()) : "unknown error";
        throw std::runtime_error("Failed to compile " + path.filename().string() + ": " + message);
    }
    return bytecode;
}

uint64_t EstimateTextureBytes(const Image& image) {
    return static_cast<uint64_t>(image.width) * image.height * 4 * 4 / 3;
}

uint64_t EstimateFramebufferBytes(const FramebufferSettings& settings) {
    const uint64_t colorBytes = settings.format == ColorFormat::RGBA16F ? 8 : 4;
    const uint64_t depthBytes = settings.hasDepth ? 4 : 0;
    return static_cast<uint64_t>(settings.width) * settings.height * (colorBytes + depthBytes);
}

} // namespace

void CheckResult(HRESULT result, const char* action) {
    if (FAILED(result)) {
        char code[16];
        std::snprintf(code, sizeof(code), "0x%08lX", static_cast<unsigned long>(result));
        throw std::runtime_error(std::string("DirectX 11 failed to ") + action + " (" + code + ")");
    }
}

// ---------------------------------------------------------------------- buffers

DirectX11VertexBuffer::DirectX11VertexBuffer(ResourceTracker& tracker, ID3D11Device& device,
                                             const std::vector<Vertex>& vertices)
    : m_tracked(tracker, ResourceType::Buffer, vertices.size() * sizeof(Vertex)),
      m_buffer(CreateStaticBuffer(device, vertices.data(), vertices.size() * sizeof(Vertex),
                                  D3D11_BIND_VERTEX_BUFFER)),
      m_vertexCount(static_cast<uint32_t>(vertices.size())) {}

DirectX11IndexBuffer::DirectX11IndexBuffer(ResourceTracker& tracker, ID3D11Device& device,
                                           const std::vector<uint32_t>& indices)
    : m_tracked(tracker, ResourceType::Buffer, indices.size() * sizeof(uint32_t)),
      m_buffer(CreateStaticBuffer(device, indices.data(), indices.size() * sizeof(uint32_t),
                                  D3D11_BIND_INDEX_BUFFER)),
      m_indexCount(static_cast<uint32_t>(indices.size())) {}

DirectX11ConstantBuffer::DirectX11ConstantBuffer(ResourceTracker& tracker, ID3D11Device& device, size_t size)
    : m_tracked(tracker, ResourceType::Buffer, size), m_size(size) {
    D3D11_BUFFER_DESC description{};
    description.ByteWidth = static_cast<UINT>(size);
    description.Usage = D3D11_USAGE_DYNAMIC;
    description.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    description.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    CheckResult(device.CreateBuffer(&description, nullptr, &m_buffer), "create a constant buffer");
}

void DirectX11ConstantBuffer::Update(ID3D11DeviceContext& context, const void* data) {
    D3D11_MAPPED_SUBRESOURCE mapped{};
    CheckResult(context.Map(m_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped), "map a constant buffer");
    std::memcpy(mapped.pData, data, m_size);
    context.Unmap(m_buffer.Get(), 0);
}

// ----------------------------------------------------------------------- shader

DirectX11Shader::DirectX11Shader(ResourceTracker& tracker, ID3D11Device& device, const ShaderConfig& config)
    : m_tracked(tracker, ResourceType::Shader, 0), m_name(config.name) {
    const std::filesystem::path path = config.directory / "DirectX" / (config.name + ".hlsl");

    const ComPtr<ID3DBlob> vertexCode = CompileStage(path, "VSMain", "vs_5_0");
    const ComPtr<ID3DBlob> pixelCode = CompileStage(path, "PSMain", "ps_5_0");

    CheckResult(device.CreateVertexShader(vertexCode->GetBufferPointer(), vertexCode->GetBufferSize(), nullptr,
                                          &m_vertexShader), "create a vertex shader");
    CheckResult(device.CreatePixelShader(pixelCode->GetBufferPointer(), pixelCode->GetBufferSize(), nullptr,
                                         &m_pixelShader), "create a pixel shader");

    const D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, position), D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, normal), D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex, uv), D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(Vertex, color), D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    CheckResult(device.CreateInputLayout(layout, static_cast<UINT>(std::size(layout)), vertexCode->GetBufferPointer(),
                                         vertexCode->GetBufferSize(), &m_inputLayout), "create an input layout");
}

void DirectX11Shader::Bind(ID3D11DeviceContext& context) const {
    context.IASetInputLayout(m_inputLayout.Get());
    context.VSSetShader(m_vertexShader.Get(), nullptr, 0);
    context.PSSetShader(m_pixelShader.Get(), nullptr, 0);
}

// ---------------------------------------------------------------------- texture

DirectX11Texture::DirectX11Texture(ResourceTracker& tracker, ID3D11Device& device, ID3D11DeviceContext& context,
                                   const Image& image, TextureUsage usage)
    : m_tracked(tracker, ResourceType::Texture, EstimateTextureBytes(image)),
      m_width(image.width), m_height(image.height) {
    D3D11_TEXTURE2D_DESC description{};
    description.Width = static_cast<UINT>(image.width);
    description.Height = static_cast<UINT>(image.height);
    description.MipLevels = 0; // full mipmap chain
    description.ArraySize = 1;
    description.Format = usage == TextureUsage::Color ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
    description.SampleDesc.Count = 1;
    description.Usage = D3D11_USAGE_DEFAULT;
    description.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET; // needed by GenerateMips
    description.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

    CheckResult(device.CreateTexture2D(&description, nullptr, &m_texture), "create a texture");
    CheckResult(device.CreateShaderResourceView(m_texture.Get(), nullptr, &m_view), "create a texture view");

    context.UpdateSubresource(m_texture.Get(), 0, nullptr, image.pixels.data(), description.Width * 4, 0);
    context.GenerateMips(m_view.Get());
}

// ------------------------------------------------------------------ framebuffer

DirectX11Framebuffer::DirectX11Framebuffer(ResourceTracker& tracker, ID3D11Device& device,
                                           const FramebufferSettings& settings)
    : m_tracked(tracker, ResourceType::Framebuffer, EstimateFramebufferBytes(settings)), m_settings(settings) {
    D3D11_TEXTURE2D_DESC color{};
    color.Width = static_cast<UINT>(settings.width);
    color.Height = static_cast<UINT>(settings.height);
    color.MipLevels = 1;
    color.ArraySize = 1;
    color.Format = settings.format == ColorFormat::RGBA16F ? DXGI_FORMAT_R16G16B16A16_FLOAT
                                                           : DXGI_FORMAT_R8G8B8A8_UNORM;
    color.SampleDesc.Count = 1;
    color.Usage = D3D11_USAGE_DEFAULT;
    color.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

    CheckResult(device.CreateTexture2D(&color, nullptr, &m_colorTexture), "create a framebuffer");
    CheckResult(device.CreateShaderResourceView(m_colorTexture.Get(), nullptr, &m_colorView), "create a color view");
    CheckResult(device.CreateRenderTargetView(m_colorTexture.Get(), nullptr, &m_renderTarget),
                "create a render target view");

    if (settings.hasDepth) {
        D3D11_TEXTURE2D_DESC depth = color;
        depth.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        depth.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        CheckResult(device.CreateTexture2D(&depth, nullptr, &m_depthTexture), "create a depth buffer");
        CheckResult(device.CreateDepthStencilView(m_depthTexture.Get(), nullptr, &m_depthView),
                    "create a depth view");
    }
}

} // namespace RenderCore
