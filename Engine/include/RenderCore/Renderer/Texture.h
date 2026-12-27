#pragma once

namespace RenderCore {

// How the texels should be interpreted when a shader samples the texture.
enum class TextureUsage {
    Color, // sRGB image, converted to linear by the GPU
    Data   // normal maps, roughness maps: values are used as they are
};

// Texture slots used by the shaders.
enum class TextureSlot { Albedo = 0, Normal = 1, Roughness = 2 };

class Texture {
public:
    virtual ~Texture() = default;
    virtual int GetWidth() const = 0;
    virtual int GetHeight() const = 0;
};

} // namespace RenderCore
