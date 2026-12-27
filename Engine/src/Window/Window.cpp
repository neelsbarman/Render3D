#include "RenderCore/Window/Window.h"

#include "RenderCore/Core/Logger.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <stdexcept>

namespace RenderCore {

namespace {

// GLFW is started with the first window and stopped with the last one.
int g_windowCount = 0;

void OnGlfwError(int code, const char* description) {
    Logger::Error("GLFW error " + std::to_string(code) + ": " + description);
}

void AcquireGlfw() {
    if (g_windowCount == 0) {
        glfwSetErrorCallback(OnGlfwError);
        if (!glfwInit()) {
            throw std::runtime_error("Failed to initialize GLFW. Is a display available?");
        }
    }
    ++g_windowCount;
}

void ReleaseGlfw() {
    --g_windowCount;
    if (g_windowCount == 0) {
        glfwTerminate();
    }
}

} // namespace

Window::Window(const WindowSettings& settings) {
    AcquireGlfw();

    glfwDefaultWindowHints();
    glfwWindowHint(GLFW_VISIBLE, settings.visible ? GLFW_TRUE : GLFW_FALSE);

    if (settings.api == GraphicsApi::OpenGL) {
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    } else {
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    }

    m_handle = glfwCreateWindow(settings.width, settings.height, settings.title.c_str(), nullptr, nullptr);
    if (!m_handle) {
        ReleaseGlfw();
        throw std::runtime_error("Failed to create a window for " + ToString(settings.api));
    }

    glfwSetWindowUserPointer(m_handle, this);
    glfwSetFramebufferSizeCallback(m_handle, OnFramebufferResized);
    glfwGetFramebufferSize(m_handle, &m_width, &m_height);
}

Window::~Window() {
    glfwDestroyWindow(m_handle);
    ReleaseGlfw();
}

void Window::PollEvents() {
    glfwPollEvents();
}

bool Window::ShouldClose() const {
    return glfwWindowShouldClose(m_handle) == GLFW_TRUE;
}

void Window::RequestClose() {
    glfwSetWindowShouldClose(m_handle, GLFW_TRUE);
}

void Window::SetSize(int width, int height) {
    glfwSetWindowSize(m_handle, width, height);
}

void Window::SetTitle(const std::string& title) {
    glfwSetWindowTitle(m_handle, title.c_str());
}

bool Window::ConsumeResize() {
    const bool resized = m_resized;
    m_resized = false;
    return resized;
}

void Window::OnFramebufferResized(GLFWwindow* handle, int width, int height) {
    auto* window = static_cast<Window*>(glfwGetWindowUserPointer(handle));
    window->m_width = width;
    window->m_height = height;
    window->m_resized = true;
}

} // namespace RenderCore
