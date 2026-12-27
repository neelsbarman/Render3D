#include "RenderCore/Scene/Frustum.h"

#include <algorithm>

namespace RenderCore {

Frustum::Frustum(const glm::mat4& viewProjection) {
    // A point is inside when -w <= x <= w, -w <= y <= w and z <= w in clip space. Written in
    // terms of the matrix rows, each inequality is a plane. The near plane is left out: it
    // differs between OpenGL and DirectX and only removes the few objects behind the camera
    // that the other planes keep.
    const glm::mat4 rows = glm::transpose(viewProjection);
    m_planes[0] = rows[3] + rows[0]; // left
    m_planes[1] = rows[3] - rows[0]; // right
    m_planes[2] = rows[3] + rows[1]; // bottom
    m_planes[3] = rows[3] - rows[1]; // top
    m_planes[4] = rows[3] - rows[2]; // far

    for (glm::vec4& plane : m_planes) {
        plane /= glm::length(glm::vec3(plane));
    }
}

bool Frustum::Intersects(const BoundingSphere& sphere) const {
    for (const glm::vec4& plane : m_planes) {
        if (glm::dot(glm::vec3(plane), sphere.center) + plane.w < -sphere.radius) {
            return false;
        }
    }
    return true;
}

BoundingSphere TransformSphere(const BoundingSphere& sphere, const glm::mat4& matrix) {
    const float largestScale = std::max({glm::length(glm::vec3(matrix[0])), glm::length(glm::vec3(matrix[1])),
                                         glm::length(glm::vec3(matrix[2]))});
    return {glm::vec3(matrix * glm::vec4(sphere.center, 1.0f)), sphere.radius * largestScale};
}

} // namespace RenderCore
