#pragma once

#include "RenderCore/Renderer/Material.h"
#include "RenderCore/Renderer/Mesh.h"
#include "RenderCore/Scene/Transform.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace RenderCore {

struct MeshInstance {
    std::shared_ptr<Mesh> mesh;
    std::shared_ptr<Material> material;
};

// Node of the scene graph. Children move together with their parent.
class Entity {
public:
    explicit Entity(std::string name) : m_name(std::move(name)) {}

    Entity& AddChild(const std::string& name);
    void AddMesh(std::shared_ptr<Mesh> mesh, std::shared_ptr<Material> material);

    // Advances the rotation and recalculates the world matrices of the whole subtree.
    void Update(float deltaSeconds, const glm::mat4& parentMatrix);

    // Calls the function for this entity and its children, skipping hidden subtrees.
    void Visit(const std::function<void(const Entity&)>& function) const;

    const std::string& GetName() const { return m_name; }
    Transform& GetTransform() { return m_transform; }
    const glm::mat4& GetWorldMatrix() const { return m_worldMatrix; }
    const std::vector<MeshInstance>& GetMeshes() const { return m_meshes; }
    const std::vector<std::unique_ptr<Entity>>& GetChildren() const { return m_children; }

    void SetRotationSpeed(const glm::vec3& degreesPerSecond) { m_rotationSpeed = degreesPerSecond; }
    void SetVisible(bool visible) { m_visible = visible; }

private:
    std::string m_name;
    Transform m_transform;
    glm::vec3 m_rotationSpeed{0.0f};
    glm::mat4 m_worldMatrix{1.0f};
    bool m_visible = true;
    std::vector<MeshInstance> m_meshes;
    std::vector<std::unique_ptr<Entity>> m_children;
};

} // namespace RenderCore
