#pragma once

#include "Chapter11/Bezier.h"
#include "Core/Mesh.h"
#include <QMatrix4x4>

// 同一组参数驱动 GPU 细分与 OpenGL 3.3 的 CPU 参考路径。
struct PatchGrid
{
    Bezier::Points controls;   // 一块双三次补丁的 16 个控制点。
    QMatrix4x4 mvp;
    QVector2D viewport;
    int tiles = 1;             // 每向补丁数。
    int inner = 2;
    int outer = 2;
    float targetPixels = 0;    // 设为零时所有补丁共用固定层级。
};

MeshData cpuTessellate(const PatchGrid &grid);
