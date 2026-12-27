#pragma once

#include <glm/glm.hpp>

namespace RenderCore {

class Window;

enum class Key { W, A, S, D, Q, E, Escape, F12 };

// Keyboard and mouse state of one window. Call Update once per frame.
class Input {
public:
    explicit Input(const Window& window);

    void Update();

    bool IsKeyDown(Key key) const;
    bool WasKeyPressed(Key key) const;
    bool IsRightMouseDown() const;

    // Mouse movement in pixels since the previous Update.
    glm::vec2 GetMouseDelta() const { return m_mousePosition - m_previousMousePosition; }

private:
    static constexpr int kKeyCount = 8;

    const Window& m_window;
    bool m_keys[kKeyCount] = {};
    bool m_previousKeys[kKeyCount] = {};
    glm::vec2 m_mousePosition{0.0f};
    glm::vec2 m_previousMousePosition{0.0f};
};

} // namespace RenderCore
