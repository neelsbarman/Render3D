#pragma once

#include "RenderCore/Renderer/Mesh.h"

#include <glm/glm.hpp>

namespace RenderCore {

// The part of the world the camera can see, stored as planes that face inwards.
class Frustum {
public:
    explicit Frustum(const glm::mat4& viewProjection);

    bool Intersects(const BoundingSphere& sphere) const;

private:
    glm::vec4 m_planes[5];
};

BoundingSphere TransformSphere(const BoundingSphere& sphere, const glm::mat4& matrix);

} // namespace RenderCore
