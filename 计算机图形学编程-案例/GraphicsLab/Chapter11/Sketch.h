#pragma once

#include "Bezier.h"
#include "Core/Mesh.h"
#include "Core/Scene.h"

namespace Sketch {
// 三种拓扑分开收集，只需各提交一次。曲线的粗线由窄矩形拼接。
struct Drawing
{
    MeshData triangles;
    MeshData lines;
    MeshData dots;
};

Drawing curve(const Frame &frame);
Drawing surface(const Frame &frame);

} // namespace Sketch
