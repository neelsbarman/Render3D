#pragma once

#include "RenderCore/Assets/Image.h"
#include "RenderCore/Renderer/Buffer.h"
#include "RenderCore/Renderer/Framebuffer.h"
#include "RenderCore/Renderer/GraphicsApi.h"
#include "RenderCore/Renderer/ResourceTracker.h"
#include "RenderCore/Renderer/Shader.h"
#include "RenderCore/Renderer/Texture.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace RenderCore {

class Window;

// Describes the GPU and driver, so benchmark results can be interpreted later.
struct DeviceInfo {
    std::string gpuName;
    std::string vendor;
    std::string driverVersion;
    std::string apiVersion;
};

struct GpuFrameTime {
    uint64_t frameIndex = 0;
    double milliseconds = 0.0;
};

struct RenderState {
    bool depthTest = true;
    bool blending = false; // transparent objects: blend and do not write depth
    bool cullBackFaces = true;
};

// The common interface of all graphics backends. Scenes, materials and the test code
// only talk to this class and never call OpenGL or DirectX directly.
class IRenderer {
public:
    virtual ~IRenderer() = default;

    virtual void Initialize(Window& window, bool vsync) = 0;
    virtual void Shutdown() = 0;

    // Resource creation. Failures throw std::runtime_error.
    virtual std::shared_ptr<VertexBuffer> CreateVertexBuffer(const std::vector<Vertex>& vertices) = 0;
    virtual std::shared_ptr<IndexBuffer> CreateIndexBuffer(const std::vector<uint32_t>& indices) = 0;
    virtual std::shared_ptr<Shader> CreateShader(const ShaderConfig& config) = 0;
    virtual std::shared_ptr<Texture> CreateTexture(const Image& image, TextureUsage usage) = 0;
    virtual std::shared_ptr<Framebuffer> CreateFramebuffer(const FramebufferSettings& settings) = 0;

    // A frame is BeginFrame, any number of draws, EndFrame and Present.
    // GPU time is measured between BeginFrame and EndFrame.
    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
    virtual void Present() = 0;

    // Render target. nullptr selects the window.
    virtual void SetRenderTarget(const Framebuffer* framebuffer) = 0;
    virtual void Clear(const glm::vec4& color) = 0;

    // Pipeline state
    virtual void SetRenderState(const RenderState& state) = 0;
    virtual void SetFrameConstants(const FrameConstants& constants) = 0;
    virtual void SetObjectConstants(const ObjectConstants& constants) = 0;
    virtual void BindShader(const Shader& shader) = 0;
    virtual void BindVertexBuffer(const VertexBuffer& buffer) = 0;
    virtual void BindIndexBuffer(const IndexBuffer& buffer) = 0;
    virtual void BindTexture(TextureSlot slot, const Texture& texture) = 0;
    virtual void BindTexture(TextureSlot slot, const Framebuffer& framebuffer) = 0;

    virtual void DrawIndexed(uint32_t indexCount) = 0;

    // Copies an RGBA8 framebuffer to the window.
    virtual void CopyToWindow(const Framebuffer& framebuffer) = 0;
    virtual void ResizeWindow(int width, int height) = 0;

    // Reads an RGBA8 framebuffer back to the CPU. The first row is the top of the image.
    virtual Image ReadPixels(const Framebuffer& framebuffer) = 0;

    // GPU times arrive a few frames late. With waitForAll the call blocks until
    // every submitted frame has been measured.
    virtual std::vector<GpuFrameTime> CollectGpuFrameTimes(bool waitForAll) = 0;

    virtual GraphicsApi GetApi() const = 0;
    virtual const DeviceInfo& GetDeviceInfo() const = 0;
    virtual const ResourceTracker& GetResourceTracker() const = 0;
    virtual uint64_t GetFrameIndex() const = 0;       // index of the current frame
    virtual uint32_t GetDrawCallCount() const = 0;    // draws since BeginFrame

    // Clip-space depth is 0..1 in DirectX and -1..1 in OpenGL.
    virtual bool UsesZeroToOneDepth() const = 0;
};

} // namespace RenderCore
