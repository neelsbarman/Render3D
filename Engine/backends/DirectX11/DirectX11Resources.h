#pragma once

#include "RenderCore/Assets/Image.h"
#include "RenderCore/Renderer/Buffer.h"
#include "RenderCore/Renderer/Framebuffer.h"
#include "RenderCore/Renderer/ResourceTracker.h"
#include "RenderCore/Renderer/Shader.h"
#include "RenderCore/Renderer/Texture.h"

#include <d3d11.h>
#include <wrl/client.h>

#include <vector>

// DirectX 11 versions of the GPU resources. ComPtr releases the COM objects.

namespace RenderCore {

using Microsoft::WRL::ComPtr;

// Throws std::runtime_error with the HRESULT if a DirectX call failed.
void CheckResult(HRESULT result, const char* action);

class DirectX11VertexBuffer : public VertexBuffer {
public:
    DirectX11VertexBuffer(ResourceTracker& tracker, ID3D11Device& device, const std::vector<Vertex>& vertices);

    uint32_t GetVertexCount() const override { return m_vertexCount; }
    ID3D11Buffer* GetBuffer() const { return m_buffer.Get(); }

private:
    TrackedResource m_tracked;
    ComPtr<ID3D11Buffer> m_buffer;
    uint32_t m_vertexCount = 0;
};

class DirectX11IndexBuffer : public IndexBuffer {
public:
    DirectX11IndexBuffer(ResourceTracker& tracker, ID3D11Device& device, const std::vector<uint32_t>& indices);

    uint32_t GetIndexCount() const override { return m_indexCount; }
    ID3D11Buffer* GetBuffer() const { return m_buffer.Get(); }

private:
    TrackedResource m_tracked;
    ComPtr<ID3D11Buffer> m_buffer;
    uint32_t m_indexCount = 0;
};

class DirectX11ConstantBuffer {
public:
    DirectX11ConstantBuffer(ResourceTracker& tracker, ID3D11Device& device, size_t size);

    void Update(ID3D11DeviceContext& context, const void* data);
    ID3D11Buffer* GetBuffer() const { return m_buffer.Get(); }

private:
    TrackedResource m_tracked;
    ComPtr<ID3D11Buffer> m_buffer;
    size_t m_size = 0;
};

class DirectX11Shader : public Shader {
public:
    DirectX11Shader(ResourceTracker& tracker, ID3D11Device& device, const ShaderConfig& config);

    const std::string& GetName() const override { return m_name; }
    void Bind(ID3D11DeviceContext& context) const;

private:
    TrackedResource m_tracked;
    std::string m_name;
    ComPtr<ID3D11VertexShader> m_vertexShader;
    ComPtr<ID3D11PixelShader> m_pixelShader;
    ComPtr<ID3D11InputLayout> m_inputLayout;
};

class DirectX11Texture : public Texture {
public:
    DirectX11Texture(ResourceTracker& tracker, ID3D11Device& device, ID3D11DeviceContext& context,
                     const Image& image, TextureUsage usage);

    int GetWidth() const override { return m_width; }
    int GetHeight() const override { return m_height; }
    ID3D11ShaderResourceView* GetView() const { return m_view.Get(); }

private:
    TrackedResource m_tracked;
    ComPtr<ID3D11Texture2D> m_texture;
    ComPtr<ID3D11ShaderResourceView> m_view;
    int m_width = 0;
    int m_height = 0;
};

class DirectX11Framebuffer : public Framebuffer {
public:
    DirectX11Framebuffer(ResourceTracker& tracker, ID3D11Device& device, const FramebufferSettings& settings);

    const FramebufferSettings& GetSettings() const override { return m_settings; }
    ID3D11Texture2D* GetColorTexture() const { return m_colorTexture.Get(); }
    ID3D11ShaderResourceView* GetColorView() const { return m_colorView.Get(); }
    ID3D11RenderTargetView* GetRenderTarget() const { return m_renderTarget.Get(); }
    ID3D11DepthStencilView* GetDepthView() const { return m_depthView.Get(); }

private:
    TrackedResource m_tracked;
    FramebufferSettings m_settings;
    ComPtr<ID3D11Texture2D> m_colorTexture;
    ComPtr<ID3D11ShaderResourceView> m_colorView;
    ComPtr<ID3D11RenderTargetView> m_renderTarget;
    ComPtr<ID3D11Texture2D> m_depthTexture;
    ComPtr<ID3D11DepthStencilView> m_depthView;
};

} // namespace RenderCore
