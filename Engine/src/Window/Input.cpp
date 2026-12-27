#include "RenderCore/Window/Input.h"

#include "RenderCore/Window/Window.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

namespace RenderCore {

namespace {

// Same order as the Key enum.
constexpr int kGlfwKeys[] = {
    GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_Q, GLFW_KEY_E, GLFW_KEY_ESCAPE, GLFW_KEY_F12,
};

glm::vec2 ReadMousePosition(const Window& window) {
    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(window.GetHandle(), &x, &y);
    return {static_cast<float>(x), static_cast<float>(y)};
}

} // namespace

Input::Input(const Window& window) : m_window(window) {
    static_assert(std::size(kGlfwKeys) == kKeyCount);
    m_mousePosition = ReadMousePosition(window);
    m_previousMousePosition = m_mousePosition;
}

void Input::Update() {
    for (int i = 0; i < kKeyCount; ++i) {
        m_previousKeys[i] = m_keys[i];
        m_keys[i] = glfwGetKey(m_window.GetHandle(), kGlfwKeys[i]) == GLFW_PRESS;
    }
    m_previousMousePosition = m_mousePosition;
    m_mousePosition = ReadMousePosition(m_window);
}

bool Input::IsKeyDown(Key key) const {
    return m_keys[static_cast<int>(key)];
}

bool Input::WasKeyPressed(Key key) const {
    const int index = static_cast<int>(key);
    return m_keys[index] && !m_previousKeys[index];
}

bool Input::IsRightMouseDown() const {
    return glfwGetMouseButton(m_window.GetHandle(), GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
}

} // namespace RenderCore
