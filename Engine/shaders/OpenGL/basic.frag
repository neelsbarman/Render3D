#version 430 core

// Physically based lighting (Cook-Torrance) with directional, point and spot lights.
// Keep in sync with shaders/DirectX/basic.hlsl.

const float PI = 3.14159265;

struct Light {
    vec4 position;   // xyz = position, w = type (0 directional, 1 point, 2 spot)
    vec4 direction;  // xyz = direction the light shines in, w = range
    vec4 color;
    vec4 coneAngles; // cosines of the inner and outer angle
};

layout(std140, binding = 0) uniform FrameConstants {
    mat4 viewProjection;
    vec4 cameraPosition;
    vec4 ambientColor; // w = number of lights
    Light lights[8];
};

layout(std140, binding = 1) uniform ObjectConstants {
    mat4 model;
    mat4 normalMatrix;
    vec4 baseColor;
    vec4 surface;      // metallic, roughness, uv scale, unlit
    vec4 textureFlags; // has albedo, normal, roughness texture
};

layout(binding = 0) uniform sampler2D albedoTexture;
layout(binding = 1) uniform sampler2D normalTexture;
layout(binding = 2) uniform sampler2D roughnessTexture;

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 uv;
in vec4 vertexColor;

layout(location = 0) out vec4 outColor;

// Builds the tangent space from screen-space derivatives, so the meshes do not
// need to store tangents.
vec3 ApplyNormalMap(vec3 normal) {
    vec3 mapped = texture(normalTexture, uv).xyz * 2.0 - 1.0;

    vec3 positionDx = dFdx(worldPosition);
    vec3 positionDy = dFdy(worldPosition);
    vec2 uvDx = dFdx(uv);
    vec2 uvDy = dFdy(uv);

    vec3 perpendicularY = cross(positionDy, normal);
    vec3 perpendicularX = cross(normal, positionDx);
    vec3 tangent = perpendicularY * uvDx.x + perpendicularX * uvDy.x;
    vec3 bitangent = perpendicularY * uvDx.y + perpendicularX * uvDy.y;
    float largest = max(dot(tangent, tangent), dot(bitangent, bitangent));
    if (largest <= 0.0) {
        return normal;
    }

    float scale = inversesqrt(largest);
    return normalize(tangent * scale * mapped.x - bitangent * scale * mapped.y + normal * mapped.z);
}

// How many microfacets face the half vector (GGX).
float NormalDistribution(float normalDotHalf, float roughness) {
    float alpha = roughness * roughness;
    float alphaSquared = alpha * alpha;
    float denominator = normalDotHalf * normalDotHalf * (alphaSquared - 1.0) + 1.0;
    return alphaSquared / (PI * denominator * denominator);
}

// How much the microfacets shadow each other (Smith with Schlick-GGX).
float GeometryShadowing(float normalDotView, float normalDotLight, float roughness) {
    float k = (roughness + 1.0) * (roughness + 1.0) / 8.0;
    float view = normalDotView / (normalDotView * (1.0 - k) + k);
    float light = normalDotLight / (normalDotLight * (1.0 - k) + k);
    return view * light;
}

// Surfaces reflect more light at grazing angles (Schlick).
vec3 Fresnel(float halfDotView, vec3 reflectance) {
    return reflectance + (1.0 - reflectance) * pow(clamp(1.0 - halfDotView, 0.0, 1.0), 5.0);
}

// Direction towards the light and the light arriving at this point.
void EvaluateLight(Light light, out vec3 toLight, out vec3 radiance) {
    radiance = light.color.rgb;
    if (light.position.w < 0.5) {
        toLight = -light.direction.xyz;
        return;
    }

    vec3 offset = light.position.xyz - worldPosition;
    float distanceToLight = max(length(offset), 0.001);
    toLight = offset / distanceToLight;

    // Inverse square falloff that reaches zero at the light's range.
    float fade = clamp(1.0 - pow(distanceToLight / light.direction.w, 4.0), 0.0, 1.0);
    radiance *= fade * fade / (distanceToLight * distanceToLight);

    if (light.position.w > 1.5) {
        float angle = dot(-toLight, light.direction.xyz);
        radiance *= smoothstep(light.coneAngles.y, light.coneAngles.x, angle);
    }
}

void main() {
    vec4 albedo = baseColor * vertexColor;
    if (textureFlags.x > 0.5) {
        albedo *= texture(albedoTexture, uv);
    }
    if (surface.w > 0.5) {
        outColor = albedo;
        return;
    }

    float metallic = surface.x;
    float roughness = surface.y;
    if (textureFlags.z > 0.5) {
        roughness *= texture(roughnessTexture, uv).r;
    }
    roughness = clamp(roughness, 0.05, 1.0);

    vec3 normal = normalize(worldNormal);
    if (textureFlags.y > 0.5) {
        normal = ApplyNormalMap(normal);
    }

    vec3 toCamera = normalize(cameraPosition.xyz - worldPosition);
    float normalDotView = max(dot(normal, toCamera), 0.001);

    // Non-metals reflect about 4 percent, metals reflect their own color.
    vec3 reflectance = mix(vec3(0.04), albedo.rgb, metallic);
    vec3 result = ambientColor.rgb * albedo.rgb;

    int lightCount = int(ambientColor.w);
    for (int i = 0; i < lightCount; ++i) {
        vec3 toLight;
        vec3 radiance;
        EvaluateLight(lights[i], toLight, radiance);

        float normalDotLight = max(dot(normal, toLight), 0.0);
        if (normalDotLight <= 0.0) {
            continue;
        }

        vec3 halfVector = normalize(toCamera + toLight);
        float normalDotHalf = max(dot(normal, halfVector), 0.0);
        vec3 fresnel = Fresnel(max(dot(halfVector, toCamera), 0.0), reflectance);

        vec3 specular = NormalDistribution(normalDotHalf, roughness) *
                        GeometryShadowing(normalDotView, normalDotLight, roughness) * fresnel /
                        (4.0 * normalDotView * normalDotLight + 0.0001);
        vec3 diffuse = (1.0 - fresnel) * (1.0 - metallic) * albedo.rgb / PI;

        result += (diffuse + specular) * radiance * normalDotLight;
    }

    outColor = vec4(result, albedo.a);
}
