#pragma once

#include "Core/Mesh.h"

// 顶点数据只生成一次，后续通过矩阵和 uniform 复用。
namespace Models {
MeshData cube();
MeshData pyramid();
MeshData orbit();
} // namespace Models
