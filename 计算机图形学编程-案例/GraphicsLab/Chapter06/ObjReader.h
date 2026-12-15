#pragma once

#include "Core/Mesh.h"
#include <QString>

// 与教材程序 6.3 对应的 OBJ 子集。只接受三角面和完整的正索引 v/vt/vn。
// 出错时返回空网格并保留文件名和出错行号，避免部分数据送入 GPU。
MeshData readObj(const QString &path, QString &error);
