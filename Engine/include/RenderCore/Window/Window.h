#pragma once

#include "RenderCore/Renderer/GraphicsApi.h"

#include <string>

struct GLFWwindow;

namespace RenderCore {

struct WindowSettings {
    std::string title = "RenderCore";
    int width = 1280;
    int height = 720;
    bool visible = true;
    GraphicsApi api = GraphicsApi::OpenGL;
};

// Owns a GLFW window. For OpenGL the window also owns the OpenGL context.
class Window {
public:
    explicit Window(const WindowSettings& settings);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    void PollEvents();
    bool ShouldClose() const;
    void RequestClose();
    void SetSize(int width, int height);
    void SetTitle(const std::string& title);

    // Size of the drawable area in pixels. Both are 0 while the window is minimized.
    int GetWidth() const { return m_width; }
    int GetHeight() const { return m_height; }

    // Returns true once after each size change.
    bool ConsumeResize();

    GLFWwindow* GetHandle() const { return m_handle; }

private:
    static void OnFramebufferResized(GLFWwindow* handle, int width, int height);

    GLFWwindow* m_handle = nullptr;
    int m_width = 0;
    int m_height = 0;
    bool m_resized = false;
};

} // namespace RenderCore
