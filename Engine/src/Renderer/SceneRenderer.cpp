#include "RenderCore/Renderer/SceneRenderer.h"

#include "RenderCore/Scene/Frustum.h"

#include <algorithm>

namespace RenderCore {

SceneRenderer::SceneRenderer(IRenderer& renderer, const std::filesystem::path& shaderDirectory,
                             int width, int height)
    : m_renderer(renderer) {
    m_toneMapShader = renderer.CreateShader({shaderDirectory, "tonemap"});
    m_whiteTexture = renderer.CreateTexture(Image{1, 1, {255, 255, 255, 255}}, TextureUsage::Data);

    // One triangle that is larger than the screen, so it covers every pixel.
    std::vector<Vertex> corners(3);
    corners[0].position = {-1.0f, -1.0f, 0.0f};
    corners[1].position = {3.0f, -1.0f, 0.0f};
    corners[2].position = {-1.0f, 3.0f, 0.0f};
    m_fullscreenVertices = renderer.CreateVertexBuffer(corners);
    m_fullscreenIndices = renderer.CreateIndexBuffer({0, 1, 2});

    Resize(width, height);
}

void SceneRenderer::Resize(int width, int height) {
    m_sceneFramebuffer = m_renderer.CreateFramebuffer({width, height, ColorFormat::RGBA16F, true});
    m_outputFramebuffer = m_renderer.CreateFramebuffer({width, height, ColorFormat::RGBA8, false});
}

void SceneRenderer::Render(const Scene& scene) {
    DrawScene(scene);
    DrawToneMapping();
}

std::vector<RenderCommand> SceneRenderer::BuildCommands(const Scene& scene, const glm::mat4& viewProjection) {
    const Frustum frustum(viewProjection);
    const glm::vec3 cameraPosition = scene.GetCamera().GetPosition();

    std::vector<RenderCommand> opaque;
    std::vector<RenderCommand> transparent;

    scene.ForEachEntity([&](const Entity& entity) {
        const glm::mat4& model = entity.GetWorldMatrix();

        for (const MeshInstance& instance : entity.GetMeshes()) {
            const BoundingSphere bounds = TransformSphere(instance.mesh->bounds, model);
            if (!frustum.Intersects(bounds)) {
                continue;
            }

            RenderCommand command;
            command.mesh = instance.mesh.get();
            command.material = instance.material.get();
            command.modelMatrix = model;
            command.distanceToCamera = glm::distance(cameraPosition, bounds.center);
            (command.material->IsTransparent() ? transparent : opaque).push_back(command);
        }
    });

    // Near objects first lets the depth test reject hidden pixels early. Transparent
    // objects need the opposite order to blend correctly. Stable sorting keeps the
    // image identical between runs when two distances are equal.
    std::stable_sort(opaque.begin(), opaque.end(), [](const RenderCommand& a, const RenderCommand& b) {
        return a.distanceToCamera < b.distanceToCamera;
    });
    std::stable_sort(transparent.begin(), transparent.end(), [](const RenderCommand& a, const RenderCommand& b) {
        return a.distanceToCamera > b.distanceToCamera;
    });

    opaque.insert(opaque.end(), transparent.begin(), transparent.end());
    return opaque;
}

void SceneRenderer::DrawScene(const Scene& scene) {
    const FramebufferSettings& target = m_sceneFramebuffer->GetSettings();
    const float aspectRatio = static_cast<float>(target.width) / static_cast<float>(target.height);
    const Camera& camera = scene.GetCamera();

    FrameConstants frame;
    frame.viewProjection =
        camera.GetProjectionMatrix(aspectRatio, m_renderer.UsesZeroToOneDepth()) * camera.GetViewMatrix();
    frame.cameraPosition = glm::vec4(camera.GetPosition(), 1.0f);

    const std::vector<Light>& lights = scene.GetLights();
    for (size_t i = 0; i < lights.size(); ++i) {
        frame.lights[i] = lights[i].ToGpuLight();
    }
    frame.ambientColor = glm::vec4(scene.GetAmbientColor(), static_cast<float>(lights.size()));

    m_renderer.SetRenderTarget(m_sceneFramebuffer.get());
    m_renderer.Clear(glm::vec4(scene.GetBackgroundColor(), 1.0f));
    m_renderer.SetFrameConstants(frame);

    for (const RenderCommand& command : BuildCommands(scene, frame.viewProjection)) {
        DrawObject(command);
    }
}

void SceneRenderer::DrawObject(const RenderCommand& command) {
    const Material& material = *command.material;

    ObjectConstants object;
    object.model = command.modelMatrix;
    object.normalMatrix = glm::mat4(glm::transpose(glm::inverse(glm::mat3(command.modelMatrix))));
    object.baseColor = material.baseColor;
    object.surface = {material.metallic, material.roughness, material.uvScale, material.unlit ? 1.0f : 0.0f};
    object.textureFlags = {material.albedoTexture ? 1.0f : 0.0f, material.normalTexture ? 1.0f : 0.0f,
                           material.roughnessTexture ? 1.0f : 0.0f, 0.0f};

    RenderState state;
    state.blending = material.IsTransparent();
    m_renderer.SetRenderState(state);

    m_renderer.BindShader(*material.shader);
    m_renderer.SetObjectConstants(object);
    m_renderer.BindTexture(TextureSlot::Albedo, material.albedoTexture ? *material.albedoTexture : *m_whiteTexture);
    m_renderer.BindTexture(TextureSlot::Normal, material.normalTexture ? *material.normalTexture : *m_whiteTexture);
    m_renderer.BindTexture(TextureSlot::Roughness,
                           material.roughnessTexture ? *material.roughnessTexture : *m_whiteTexture);
    m_renderer.BindVertexBuffer(*command.mesh->vertexBuffer);
    m_renderer.BindIndexBuffer(*command.mesh->indexBuffer);
    m_renderer.DrawIndexed(command.mesh->indexBuffer->GetIndexCount());
}

void SceneRenderer::DrawToneMapping() {
    m_renderer.SetRenderTarget(m_outputFramebuffer.get());
    m_renderer.SetRenderState({.depthTest = false, .blending = false, .cullBackFaces = false});
    m_renderer.BindShader(*m_toneMapShader);
    m_renderer.BindTexture(TextureSlot::Albedo, *m_sceneFramebuffer);
    m_renderer.BindVertexBuffer(*m_fullscreenVertices);
    m_renderer.BindIndexBuffer(*m_fullscreenIndices);
    m_renderer.DrawIndexed(3);
}

} // namespace RenderCore
