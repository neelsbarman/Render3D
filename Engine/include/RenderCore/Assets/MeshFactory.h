#pragma once

#include "RenderCore/Renderer/Mesh.h"

namespace RenderCore {

// Basic shapes, all centered at the origin.
MeshData CreateCube();                              // edge length 1
MeshData CreatePlane();                             // 1 x 1 on the XZ plane, facing up
MeshData CreateSphere(int segments = 48, int rings = 24); // diameter 1

} // namespace RenderCore
