#pragma once

namespace RenderCore {

class Camera;
class Input;

// Free-flying camera for the interactive mode: WASD, Q/E and the right mouse button.
void UpdateCameraFromInput(Camera& camera, const Input& input, float deltaSeconds);

} // namespace RenderCore
