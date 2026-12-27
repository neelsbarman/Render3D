// Compresses the HDR scene into the 0..1 range of the display and applies gamma.

Texture2D sceneTexture : register(t0);
SamplerState textureSampler : register(s0);

struct PixelInput {
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
};

// Full-screen triangle. The positions are already in clip space.
PixelInput VSMain(float3 position : POSITION) {
    PixelInput output;
    output.position = float4(position, 1.0);
    // DirectX puts v = 0 at the top of a texture, OpenGL at the bottom.
    output.uv = float2(position.x * 0.5 + 0.5, 0.5 - position.y * 0.5);
    return output;
}

float4 PSMain(PixelInput input) : SV_TARGET {
    float3 color = sceneTexture.Sample(textureSampler, input.uv).rgb;

    // ACES approximation by Krzysztof Narkowicz
    color = saturate((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14));

    return float4(pow(color, 1.0 / 2.2), 1.0);
}
