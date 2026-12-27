#pragma once

#include "RenderCore/Scene/Camera.h"
#include "RenderCore/Scene/Entity.h"
#include "RenderCore/Scene/Light.h"

#include <functional>
#include <string>
#include <vector>

namespace RenderCore {

// Everything that is needed to draw a frame: entities, camera and lights.
class Scene {
public:
    explicit Scene(std::string name) : m_name(std::move(name)), m_root("root") {}

    void Update(float deltaSeconds);

    // Throws std::runtime_error when there are more lights than the shaders support.
    void AddLight(const Light& light);

    void ForEachEntity(const std::function<void(const Entity&)>& function) const { m_root.Visit(function); }

    // Number of visible entities that have a mesh.
    int GetObjectCount() const;

    const std::string& GetName() const { return m_name; }
    Entity& GetRoot() { return m_root; }
    Camera& GetCamera() { return m_camera; }
    const Camera& GetCamera() const { return m_camera; }
    const std::vector<Light>& GetLights() const { return m_lights; }

    void SetAmbientColor(const glm::vec3& color) { m_ambientColor = color; }
    void SetBackgroundColor(const glm::vec3& color) { m_backgroundColor = color; }
    const glm::vec3& GetAmbientColor() const { return m_ambientColor; }
    const glm::vec3& GetBackgroundColor() const { return m_backgroundColor; }

private:
    std::string m_name;
    Entity m_root;
    Camera m_camera;
    std::vector<Light> m_lights;
    glm::vec3 m_ambientColor{0.03f};
    glm::vec3 m_backgroundColor{0.05f};
};

} // namespace RenderCore
