// These tests run once for every graphics API and need a real GPU. They are skipped when an
// API is not available, for example DirectX 11 on Linux or on a machine without a display.

#include "RenderCore/Assets/AssetManager.h"
#include "RenderCore/Core/Config.h"
#include "RenderCore/Renderer/RendererFactory.h"
#include "RenderCore/Renderer/SceneRenderer.h"
#include "RenderCore/Scene/SceneLoader.h"
#include "RenderCore/Window/Window.h"

#include <gtest/gtest.h>

#include <fstream>

using namespace RenderCore;

class RendererTests : public testing::TestWithParam<GraphicsApi> {
protected:
    void SetUp() override {
        WindowSettings settings;
        settings.width = 320;
        settings.height = 240;
        settings.visible = false;
        settings.api = GetParam();
        try {
            m_window = std::make_unique<Window>(settings);
            m_renderer = CreateRenderer(GetParam());
            m_renderer->Initialize(*m_window, false);
        } catch (const std::exception& error) {
            GTEST_SKIP() << ToString(GetParam()) << " is not available: " << error.what();
        }
    }

    // Draws a full-screen triangle with the given corner colors.
    Image DrawTriangle(const glm::vec4& color, const Framebuffer& target, float depth = 0.5f, bool clear = true) {
        std::vector<Vertex> corners(3);
        corners[0].position = {-1.0f, -1.0f, depth};
        corners[1].position = {3.0f, -1.0f, depth};
        corners[2].position = {-1.0f, 3.0f, depth};
        for (Vertex& corner : corners) {
            corner.color = color;
        }
        const auto vertices = m_renderer->CreateVertexBuffer(corners);
        const auto indices = m_renderer->CreateIndexBuffer({0, 1, 2});
        const auto shader = m_renderer->CreateShader({m_resources / "shaders", "triangle"});

        m_renderer->BeginFrame();
        m_renderer->SetRenderTarget(&target);
        if (clear) {
            m_renderer->Clear({0.0f, 0.0f, 0.0f, 1.0f});
        }
        m_renderer->SetRenderState({.blending = color.a < 1.0f});
        m_renderer->BindShader(*shader);
        m_renderer->BindVertexBuffer(*vertices);
        m_renderer->BindIndexBuffer(*indices);
        m_renderer->DrawIndexed(3);
        m_renderer->EndFrame();
        return m_renderer->ReadPixels(target);
    }

    Image RenderScene(const std::string& name, int width, int height) {
        AssetManager assets(*m_renderer, m_resources);
        const auto scene = LoadScene(FindSceneFile(m_resources / "scenes", name), assets);
        SceneRenderer sceneRenderer(*m_renderer, m_resources / "shaders", width, height);
        m_renderer->BeginFrame();
        sceneRenderer.Render(*scene);
        m_renderer->EndFrame();
        return m_renderer->ReadPixels(sceneRenderer.GetOutput());
    }

    std::filesystem::path m_resources = GetExecutableDirectory();
    std::unique_ptr<Window> m_window;
    std::unique_ptr<IRenderer> m_renderer;
};

TEST_P(RendererTests, ReportsTheDevice) {
    EXPECT_FALSE(m_renderer->GetDeviceInfo().gpuName.empty());
    EXPECT_FALSE(m_renderer->GetDeviceInfo().driverVersion.empty());
}

TEST_P(RendererTests, DrawsTheExpectedColor) {
    const auto target = m_renderer->CreateFramebuffer({16, 16, ColorFormat::RGBA8, true});
    const Image image = DrawTriangle({1.0f, 0.0f, 0.2f, 1.0f}, *target);

    ASSERT_EQ(image.pixels.size(), 16u * 16u * 4u);
    EXPECT_EQ(image.pixels[0], 255);
    EXPECT_EQ(image.pixels[1], 0);
    EXPECT_EQ(image.pixels[2], 51);
    EXPECT_EQ(m_renderer->GetDrawCallCount(), 1u);
}

TEST_P(RendererTests, DepthTestKeepsTheNearestTriangle) {
    const auto target = m_renderer->CreateFramebuffer({16, 16, ColorFormat::RGBA8, true});
    DrawTriangle({1.0f, 0.0f, 0.0f, 1.0f}, *target, 0.2f);
    const Image image = DrawTriangle({0.0f, 1.0f, 0.0f, 1.0f}, *target, 0.8f, false);

    EXPECT_EQ(image.pixels[0], 255) << "the red triangle is closer";
    EXPECT_EQ(image.pixels[1], 0);
}

TEST_P(RendererTests, BlendingMixesColors) {
    const auto target = m_renderer->CreateFramebuffer({16, 16, ColorFormat::RGBA8, true});
    DrawTriangle({1.0f, 0.0f, 0.0f, 1.0f}, *target, 0.8f);
    const Image image = DrawTriangle({0.0f, 1.0f, 0.0f, 0.5f}, *target, 0.2f, false);

    EXPECT_NEAR(image.pixels[0], 128, 1);
    EXPECT_NEAR(image.pixels[1], 128, 1);
}

TEST_P(RendererTests, FirstImageRowIsTheTop) {
    // Only the upper half of the image is covered.
    std::vector<Vertex> corners(4);
    corners[0].position = {-1.0f, 0.0f, 0.5f};
    corners[1].position = {1.0f, 0.0f, 0.5f};
    corners[2].position = {1.0f, 1.0f, 0.5f};
    corners[3].position = {-1.0f, 1.0f, 0.5f};
    const auto vertices = m_renderer->CreateVertexBuffer(corners);
    const auto indices = m_renderer->CreateIndexBuffer({0, 1, 2, 0, 2, 3});
    const auto shader = m_renderer->CreateShader({m_resources / "shaders", "triangle"});
    const auto target = m_renderer->CreateFramebuffer({8, 8, ColorFormat::RGBA8, false});

    m_renderer->BeginFrame();
    m_renderer->SetRenderTarget(target.get());
    m_renderer->Clear({0.0f, 0.0f, 0.0f, 1.0f});
    m_renderer->SetRenderState({.depthTest = false});
    m_renderer->BindShader(*shader);
    m_renderer->BindVertexBuffer(*vertices);
    m_renderer->BindIndexBuffer(*indices);
    m_renderer->DrawIndexed(6);
    m_renderer->EndFrame();

    const Image image = m_renderer->ReadPixels(*target);
    EXPECT_EQ(image.pixels[0], 255) << "top left";
    EXPECT_EQ(image.pixels[7 * 8 * 4], 0) << "bottom left";
}

TEST_P(RendererTests, ReportsShaderErrors) {
    const std::filesystem::path directory = std::filesystem::temp_directory_path() / "rendercore-shader-test";
    std::filesystem::create_directories(directory / "OpenGL");
    std::filesystem::create_directories(directory / "DirectX");
    std::ofstream(directory / "OpenGL" / "broken.vert") << "#version 430 core\nvoid main() { undefined(); }\n";
    std::ofstream(directory / "DirectX" / "broken.hlsl") << "float4 VSMain() : SV_POSITION { return undefined; }\n";

    EXPECT_THROW(m_renderer->CreateShader({directory, "broken"}), std::runtime_error);
    EXPECT_THROW(m_renderer->CreateShader({directory, "missing"}), std::runtime_error);
    EXPECT_EQ(m_renderer->GetResourceTracker().GetCount(ResourceType::Shader), 0);

    std::filesystem::remove_all(directory);
}

TEST_P(RendererTests, RejectsEmptyBuffers) {
    EXPECT_THROW(m_renderer->CreateVertexBuffer({}), std::runtime_error);
    EXPECT_THROW(m_renderer->CreateIndexBuffer({}), std::runtime_error);
}

TEST_P(RendererTests, MeasuresGpuTimeOfEveryFrame) {
    const auto target = m_renderer->CreateFramebuffer({640, 480, ColorFormat::RGBA8, true});
    const uint64_t firstFrame = m_renderer->GetFrameIndex() + 1;
    for (int i = 0; i < 5; ++i) {
        DrawTriangle({1.0f, 1.0f, 1.0f, 1.0f}, *target);
    }

    const std::vector<GpuFrameTime> times = m_renderer->CollectGpuFrameTimes(true);
    ASSERT_FALSE(times.empty());
    EXPECT_LE(times.size(), 5u);
    for (const GpuFrameTime& time : times) {
        EXPECT_GE(time.frameIndex, firstFrame);
        EXPECT_GE(time.milliseconds, 0.0);
        EXPECT_LT(time.milliseconds, 1000.0);
    }
}

TEST_P(RendererTests, RendersTheSameImageEveryTime) {
    const Image first = RenderScene("LightingScene", 320, 180);
    const Image second = RenderScene("LightingScene", 320, 180);
    EXPECT_EQ(first.pixels, second.pixels);
}

TEST_P(RendererTests, ReleasesAllResourcesOfAScene) {
    const int before = m_renderer->GetResourceTracker().GetTotalCount();
    RenderScene("PBRScene", 160, 90);
    EXPECT_EQ(m_renderer->GetResourceTracker().GetTotalCount(), before);
}

TEST_P(RendererTests, SurvivesWindowResize) {
    m_renderer->ResizeWindow(500, 300);
    const auto target = m_renderer->CreateFramebuffer({500, 300, ColorFormat::RGBA8, true});
    DrawTriangle({1.0f, 1.0f, 1.0f, 1.0f}, *target);
    EXPECT_NO_THROW({
        m_renderer->CopyToWindow(*target);
        m_renderer->Present();
    });
}

INSTANTIATE_TEST_SUITE_P(AllApis, RendererTests, testing::Values(GraphicsApi::OpenGL, GraphicsApi::DirectX11),
                         [](const auto& info) { return ToString(info.param); });
