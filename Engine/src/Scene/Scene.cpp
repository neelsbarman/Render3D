#include "RenderCore/Scene/Scene.h"

#include <stdexcept>

namespace RenderCore {

void Scene::Update(float deltaSeconds) {
    m_root.Update(deltaSeconds, glm::mat4(1.0f));
}

void Scene::AddLight(const Light& light) {
    if (m_lights.size() >= kMaxLights) {
        throw std::runtime_error("A scene can have at most " + std::to_string(kMaxLights) + " lights");
    }
    m_lights.push_back(light);
}

int Scene::GetObjectCount() const {
    int count = 0;
    ForEachEntity([&count](const Entity& entity) {
        if (!entity.GetMeshes().empty()) {
            ++count;
        }
    });
    return count;
}

} // namespace RenderCore
