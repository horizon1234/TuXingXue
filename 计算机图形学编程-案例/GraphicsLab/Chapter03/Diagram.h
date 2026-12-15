#pragma once

#include "Core/Mesh.h"

// 教学图的局部坐标都以一个单位为基准。改变矩阵就能复用同一份顶点。
namespace Diagram {
MeshData grid();
MeshData circle();
MeshData arrow();
MeshData bar();
MeshData house();
} // namespace Diagram
