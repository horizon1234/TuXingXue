#pragma once

#include "Core/Mesh.h"
#include <QImage>

// 同一高度函数生成法线图、顶点置换使用的高度图。共享 UV 便于比较两种效果。
namespace Relief {
MeshData grid(int segments);
QImage surfaceMap();
}
