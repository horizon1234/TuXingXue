#pragma once

#include "Core/Mesh.h"

// 只生成 CPU 端数据。第 7 章用同一份几何体对照不同着色算法。
// segments 同时控制网格的行列数，至少 3。环面主半径为 0.7，管半径应在 (0, 0.7) 内。
MeshData makeSphere(int segments);
MeshData makeTorus(int segments, float tubeRadius = 0.3f);
