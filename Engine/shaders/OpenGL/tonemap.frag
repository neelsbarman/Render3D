#version 430 core

// Compresses the HDR scene into the 0..1 range of the display and applies gamma.

layout(binding = 0) uniform sampler2D sceneTexture;

in vec2 uv;

layout(location = 0) out vec4 outColor;

void main() {
    vec3 color = texture(sceneTexture, uv).rgb;

    // ACES approximation by Krzysztof Narkowicz
    color = clamp((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14), 0.0, 1.0);

    outColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
