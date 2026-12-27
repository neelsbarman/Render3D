#pragma once

namespace RenderCore {

enum class ColorFormat {
    RGBA8,  // final image, 0..1
    RGBA16F // HDR, used while lighting is calculated
};

struct FramebufferSettings {
    int width = 0;
    int height = 0;
    ColorFormat format = ColorFormat::RGBA8;
    bool hasDepth = true;
};

// Off-screen render target with one color texture and an optional depth buffer.
class Framebuffer {
public:
    virtual ~Framebuffer() = default;
    virtual const FramebufferSettings& GetSettings() const = 0;
};

} // namespace RenderCore
