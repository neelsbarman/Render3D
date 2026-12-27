#include "RenderCore/Scene/Entity.h"

namespace RenderCore {

Entity& Entity::AddChild(const std::string& name) {
    m_children.push_back(std::make_unique<Entity>(name));
    return *m_children.back();
}

void Entity::AddMesh(std::shared_ptr<Mesh> mesh, std::shared_ptr<Material> material) {
    m_meshes.push_back({std::move(mesh), std::move(material)});
}

void Entity::Update(float deltaSeconds, const glm::mat4& parentMatrix) {
    m_transform.rotationDegrees += m_rotationSpeed * deltaSeconds;
    m_worldMatrix = parentMatrix * m_transform.GetMatrix();

    for (const auto& child : m_children) {
        child->Update(deltaSeconds, m_worldMatrix);
    }
}

void Entity::Visit(const std::function<void(const Entity&)>& function) const {
    if (!m_visible) {
        return;
    }
    function(*this);
    for (const auto& child : m_children) {
        child->Visit(function);
    }
}

} // namespace RenderCore
