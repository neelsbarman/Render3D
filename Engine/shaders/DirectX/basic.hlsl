// Physically based lighting (Cook-Torrance) with directional, point and spot lights.
// Keep in sync with shaders/OpenGL/basic.vert and basic.frag.

static const float PI = 3.14159265;

struct Light {
    float4 position;   // xyz = position, w = type (0 directional, 1 point, 2 spot)
    float4 direction;  // xyz = direction the light shines in, w = range
    float4 color;
    float4 coneAngles; // cosines of the inner and outer angle
};

cbuffer FrameConstants : register(b0) {
    float4x4 viewProjection;
    float4 cameraPosition;
    float4 ambientColor; // w = number of lights
    Light lights[8];
};

cbuffer ObjectConstants : register(b1) {
    float4x4 model;
    float4x4 normalMatrix;
    float4 baseColor;
    float4 surface;      // metallic, roughness, uv scale, unlit
    float4 textureFlags; // has albedo, normal, roughness texture
};

Texture2D albedoTexture : register(t0);
Texture2D normalTexture : register(t1);
Texture2D roughnessTexture : register(t2);
SamplerState textureSampler : register(s0);

struct VertexInput {
    float3 position : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD;
    float4 color : COLOR;
};

struct PixelInput {
    float4 position : SV_POSITION;
    float3 worldPosition : POSITION;
    float3 worldNormal : NORMAL;
    float2 uv : TEXCOORD;
    float4 color : COLOR;
};

// Transforms each vertex from model space to clip space.
PixelInput VSMain(VertexInput input) {
    PixelInput output;
    float4 world = mul(model, float4(input.position, 1.0));
    output.position = mul(viewProjection, world);
    output.worldPosition = world.xyz;
    output.worldNormal = mul((float3x3)normalMatrix, input.normal);
    output.uv = input.uv * surface.z;
    output.color = input.color;
    return output;
}

// Builds the tangent space from screen-space derivatives, so the meshes do not
// need to store tangents.
float3 ApplyNormalMap(float3 normal, float3 worldPosition, float2 uv) {
    float3 mapped = normalTexture.Sample(textureSampler, uv).xyz * 2.0 - 1.0;

    // Screen y points down in DirectX and up in OpenGL, hence the minus signs.
    float3 positionDx = ddx(worldPosition);
    float3 positionDy = -ddy(worldPosition);
    float2 uvDx = ddx(uv);
    float2 uvDy = -ddy(uv);

    float3 perpendicularY = cross(positionDy, normal);
    float3 perpendicularX = cross(normal, positionDx);
    float3 tangent = perpendicularY * uvDx.x + perpendicularX * uvDy.x;
    float3 bitangent = perpendicularY * uvDx.y + perpendicularX * uvDy.y;
    float largest = max(dot(tangent, tangent), dot(bitangent, bitangent));
    if (largest <= 0.0) {
        return normal;
    }

    float scale = rsqrt(largest);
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
float3 Fresnel(float halfDotView, float3 reflectance) {
    return reflectance + (1.0 - reflectance) * pow(saturate(1.0 - halfDotView), 5.0);
}

// Direction towards the light and the light arriving at this point.
void EvaluateLight(Light light, float3 worldPosition, out float3 toLight, out float3 radiance) {
    radiance = light.color.rgb;
    if (light.position.w < 0.5) {
        toLight = -light.direction.xyz;
        return;
    }

    float3 offset = light.position.xyz - worldPosition;
    float distanceToLight = max(length(offset), 0.001);
    toLight = offset / distanceToLight;

    // Inverse square falloff that reaches zero at the light's range.
    float fade = saturate(1.0 - pow(distanceToLight / light.direction.w, 4.0));
    radiance *= fade * fade / (distanceToLight * distanceToLight);

    if (light.position.w > 1.5) {
        float angle = dot(-toLight, light.direction.xyz);
        radiance *= smoothstep(light.coneAngles.y, light.coneAngles.x, angle);
    }
}

float4 PSMain(PixelInput input) : SV_TARGET {
    float4 albedo = baseColor * input.color;
    if (textureFlags.x > 0.5) {
        albedo *= albedoTexture.Sample(textureSampler, input.uv);
    }
    if (surface.w > 0.5) {
        return albedo;
    }

    float metallic = surface.x;
    float roughness = surface.y;
    if (textureFlags.z > 0.5) {
        roughness *= roughnessTexture.Sample(textureSampler, input.uv).r;
    }
    roughness = clamp(roughness, 0.05, 1.0);

    float3 normal = normalize(input.worldNormal);
    if (textureFlags.y > 0.5) {
        normal = ApplyNormalMap(normal, input.worldPosition, input.uv);
    }

    float3 toCamera = normalize(cameraPosition.xyz - input.worldPosition);
    float normalDotView = max(dot(normal, toCamera), 0.001);

    // Non-metals reflect about 4 percent, metals reflect their own color.
    float3 reflectance = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metallic);
    float3 result = ambientColor.rgb * albedo.rgb;

    int lightCount = int(ambientColor.w);
    for (int i = 0; i < lightCount; ++i) {
        float3 toLight;
        float3 radiance;
        EvaluateLight(lights[i], input.worldPosition, toLight, radiance);

        float normalDotLight = max(dot(normal, toLight), 0.0);
        if (normalDotLight <= 0.0) {
            continue;
        }

        float3 halfVector = normalize(toCamera + toLight);
        float normalDotHalf = max(dot(normal, halfVector), 0.0);
        float3 fresnel = Fresnel(max(dot(halfVector, toCamera), 0.0), reflectance);

        float3 specular = NormalDistribution(normalDotHalf, roughness) *
                          GeometryShadowing(normalDotView, normalDotLight, roughness) * fresnel /
                          (4.0 * normalDotView * normalDotLight + 0.0001);
        float3 diffuse = (1.0 - fresnel) * (1.0 - metallic) * albedo.rgb / PI;

        result += (diffuse + specular) * radiance * normalDotLight;
    }

    return float4(result, albedo.a);
}
