#include "PerfLab.h"

#include "RenderCore/Assets/AssetManager.h"
#include "RenderCore/Assets/MeshFactory.h"
#include "RenderCore/Core/Config.h"
#include "RenderCore/Renderer/RendererFactory.h"
#include "RenderCore/Renderer/SceneRenderer.h"
#include "RenderCore/Window/Window.h"

#include <glad/gl.h>

#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace RenderCore;

namespace {

// Hidden window with an OpenGL renderer.
struct GpuContext {
    Window window{WindowSettings{"RenderCore Performance Lab", 640, 360, false, GraphicsApi::OpenGL}};
    std::unique_ptr<IRenderer> renderer = CreateRenderer(GraphicsApi::OpenGL);

    GpuContext() { renderer->Initialize(window, false); }
};

// Each group calculates 8 x 8 elements of the result matrix.
const char* kMatrixShader = R"(
#version 430 core
layout(local_size_x = 8, local_size_y = 8) in;
layout(std430, binding = 0) readonly buffer MatrixA { float a[]; };
layout(std430, binding = 1) readonly buffer MatrixB { float b[]; };
layout(std430, binding = 2) writeonly buffer Result { float result[]; };
layout(location = 0) uniform int size;

void main() {
    int row = int(gl_GlobalInvocationID.y);
    int column = int(gl_GlobalInvocationID.x);
    float sum = 0.0;
    for (int k = 0; k < size; ++k) {
        sum += a[row * size + k] * b[k * size + column];
    }
    result[row * size + column] = sum;
}
)";

GLuint CreateComputeProgram(const char* source) {
    const GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    const GLuint program = glCreateProgram();
    glAttachShader(program, shader);
    glLinkProgram(program);
    glDeleteShader(shader);

    GLint succeeded = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &succeeded);
    if (!succeeded) {
        char message[1024] = {};
        glGetProgramInfoLog(program, sizeof(message), nullptr, message);
        glDeleteProgram(program);
        throw std::runtime_error(std::string("Failed to build the compute shader: ") + message);
    }
    return program;
}

// Average CPU submission time and GPU time of a scene.
struct FrameCost {
    double cpuMs = 0.0;
    double gpuMs = 0.0;
};

FrameCost MeasureScene(IRenderer& renderer, SceneRenderer& sceneRenderer, Scene& scene) {
    // The driver still optimizes the shaders during the first frames.
    constexpr int kWarmup = 300;
    constexpr int kFrames = 150;

    for (int i = 0; i < kWarmup; ++i) {
        renderer.BeginFrame();
        sceneRenderer.Render(scene);
        renderer.EndFrame();
        renderer.Present();
    }
    renderer.CollectGpuFrameTimes(true);

    std::vector<double> cpuTimes;
    for (int i = 0; i < kFrames; ++i) {
        const auto start = std::chrono::steady_clock::now();
        renderer.BeginFrame();
        sceneRenderer.Render(scene);
        renderer.EndFrame();
        cpuTimes.push_back(
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        renderer.Present();
    }

    std::vector<double> gpuTimes;
    for (const GpuFrameTime& time : renderer.CollectGpuFrameTimes(true)) {
        gpuTimes.push_back(time.milliseconds);
    }
    std::sort(cpuTimes.begin(), cpuTimes.end());
    std::sort(gpuTimes.begin(), gpuTimes.end());
    return {cpuTimes[cpuTimes.size() / 2], gpuTimes[gpuTimes.size() / 2]};
}

std::shared_ptr<Mesh> UploadSphere(IRenderer& renderer, int segments, int rings) {
    const MeshData data = CreateSphere(segments, rings);
    auto mesh = std::make_shared<Mesh>();
    mesh->vertexBuffer = renderer.CreateVertexBuffer(data.vertices);
    mesh->indexBuffer = renderer.CreateIndexBuffer(data.indices);
    mesh->bounds = CalculateBoundingSphere(data.vertices);
    return mesh;
}

// A flat grid of equal objects in front of the camera.
Scene CreateGridScene(const std::shared_ptr<Mesh>& mesh, const std::shared_ptr<Material>& material, int count) {
    Scene scene("PerfLab");
    scene.GetCamera().SetPosition({0.0f, 0.0f, 12.0f});
    scene.GetCamera().LookAt({0.0f, 0.0f, 0.0f});
    scene.AddLight(Light{});

    const int perRow = static_cast<int>(std::ceil(std::sqrt(count)));
    const float spacing = 8.0f / static_cast<float>(perRow);
    for (int i = 0; i < count; ++i) {
        Entity& entity = scene.GetRoot().AddChild("object");
        entity.GetTransform().position = {(i % perRow + 0.5f) * spacing - 4.0f, (i / perRow + 0.5f) * spacing - 4.0f, 0.0f};
        entity.GetTransform().scale = glm::vec3(spacing * 0.8f);
        entity.AddMesh(mesh, material);
    }
    scene.Update(0.0f);
    return scene;
}

} // namespace

// The GPU wins on large matrices because thousands of elements are calculated at once. On
// small ones, copying the data and starting the work costs more than it saves.
void RunCpuVersusGpu(Report& report) {
    GpuContext context;
    const GLuint program = CreateComputeProgram(kMatrixShader);

    for (const int size : {64, 256, 1024}) {
        const std::vector<float> a = CreateRandomMatrix(size, 1);
        const std::vector<float> b = CreateRandomMatrix(size, 2);
        std::vector<float> cpuResult(a.size());
        std::vector<float> gpuResult(a.size());
        const auto bytes = static_cast<GLsizeiptr>(a.size() * sizeof(float));
        const std::string label = std::to_string(size) + "x" + std::to_string(size);

        report.push_back({"CPU vs GPU matrix", "CPU cache-blocked", label, MeasureMilliseconds([&] {
            MultiplyBlocked(a, b, cpuResult, size);
            g_sink = cpuResult[0];
        }, 5)});

        GLuint buffers[3] = {};
        glGenBuffers(3, buffers);
        for (GLuint i = 0; i < 3; ++i) {
            glBindBufferBase(GL_SHADER_STORAGE_BUFFER, i, buffers[i]);
            glBufferData(GL_SHADER_STORAGE_BUFFER, bytes, nullptr, GL_DYNAMIC_COPY);
        }

        // Includes the upload and the download, because a real program needs both.
        report.push_back({"CPU vs GPU matrix", "GPU compute shader", label, MeasureMilliseconds([&] {
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffers[0]);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, bytes, a.data());
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffers[1]);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, bytes, b.data());

            glUseProgram(program);
            glUniform1i(0, size);
            glDispatchCompute(static_cast<GLuint>(size) / 8, static_cast<GLuint>(size) / 8, 1);
            glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);

            glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffers[2]);
            glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, bytes, gpuResult.data());
        }, 5)});
        glDeleteBuffers(3, buffers);

        // A fast but wrong result would make the comparison worthless.
        for (size_t i = 0; i < cpuResult.size(); ++i) {
            if (std::abs(cpuResult[i] - gpuResult[i]) > 0.01f) {
                glDeleteProgram(program);
                throw std::runtime_error("CPU and GPU matrix results differ");
            }
        }
    }
    glDeleteProgram(program);
}

// The same number of triangles, split into more and more draw calls. The GPU work stays
// similar while the CPU has to submit more commands.
void RunDrawCalls(Report& report) {
    GpuContext context;
    const std::filesystem::path resources = GetExecutableDirectory();
    AssetManager assets(*context.renderer, resources);
    SceneRenderer sceneRenderer(*context.renderer, resources / "shaders", 1280, 720);
    const auto material = std::make_shared<Material>();
    material->shader = assets.GetShader("basic");

    struct Setup {
        int objects;
        int segments;
        int rings;
    };
    // objects * segments * rings is always 819,200
    for (const Setup& setup : {Setup{4, 640, 320}, Setup{100, 128, 64}, Setup{1600, 32, 16}, Setup{6400, 16, 8}}) {
        Scene scene = CreateGridScene(UploadSphere(*context.renderer, setup.segments, setup.rings), material,
                                      setup.objects);
        const FrameCost cost = MeasureScene(*context.renderer, sceneRenderer, scene);
        const std::string label = std::to_string(setup.objects) + " draws";
        report.push_back({"Draw calls, equal triangles", "CPU submit time", label, cost.cpuMs});
        report.push_back({"Draw calls, equal triangles", "GPU time", label, cost.gpuMs});
    }
}

// The same number of draw calls with more and more triangles. Now the GPU does the extra work.
void RunSceneComplexity(Report& report) {
    GpuContext context;
    const std::filesystem::path resources = GetExecutableDirectory();
    AssetManager assets(*context.renderer, resources);
    SceneRenderer sceneRenderer(*context.renderer, resources / "shaders", 1280, 720);
    const auto material = std::make_shared<Material>();
    material->shader = assets.GetShader("basic");

    for (const int rings : {8, 32, 128, 256}) {
        const auto mesh = UploadSphere(*context.renderer, rings * 2, rings);
        Scene scene = CreateGridScene(mesh, material, 100);
        const FrameCost cost = MeasureScene(*context.renderer, sceneRenderer, scene);
        const std::string label = std::to_string(mesh->indexBuffer->GetIndexCount() / 3 * 100 / 1000) + "k triangles";
        report.push_back({"Scene complexity, 100 draws", "CPU submit time", label, cost.cpuMs});
        report.push_back({"Scene complexity, 100 draws", "GPU time", label, cost.gpuMs});
    }
}
