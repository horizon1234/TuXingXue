#include "Models.h"

#include <cmath>

namespace {
// 位置相同但颜色不同的顶点分别保存。三角形从外部看按逆时针排列。
void triangle(MeshData &data, QVector3D a, QVector3D b, QVector3D c, float shade)
{
    const QVector3D faceColor{shade, shade, shade};
    for (const auto &point : {a, b, c})
        data.vertices.push_back({point, {}, {}, faceColor});
}

void quad(MeshData &data, QVector3D a, QVector3D b, QVector3D c, QVector3D d, float shade)
{
    // 沿 AC 分割。第二个三角形仍按同一环绕顺序排列。
    triangle(data, a, b, c, shade);
    triangle(data, a, c, d, shade);
}
} // namespace

MeshData Models::cube()
{
    MeshData data;
    // 从 +Z 看，正面 ABCD 按逆时针排列，EFGH 是相应的背面角点。
    const QVector3D a{-1, -1, 1}, b{1, -1, 1}, c{1, 1, 1}, d{-1, 1, 1};
    const QVector3D e{-1, -1, -1}, f{1, -1, -1}, g{1, 1, -1}, h{-1, 1, -1};

    // 用相对明暗辨认六个面。这里的明暗固定在模型上，第 7 章再计算光照。
    quad(data, a, b, c, d, 0.85f); // +Z
    quad(data, d, c, g, h, 1.00f); // +Y
    quad(data, e, f, b, a, 0.46f); // −Y
    quad(data, b, f, g, c, 0.62f); // +X
    quad(data, e, a, d, h, 0.74f); // −X
    quad(data, f, e, h, g, 0.54f); // −Z
    return data;
}

MeshData Models::pyramid()
{
    MeshData data;
    const QVector3D a{-1, -1, 1}, b{1, -1, 1}, c{1, -1, -1}, d{-1, -1, -1}, tip{0, 1, 0};
    triangle(data, a, b, tip, 1.0f);
    triangle(data, b, c, tip, 0.65f);
    triangle(data, c, d, tip, 0.87f);
    triangle(data, d, a, tip, 0.5f);
    quad(data, a, d, c, b, 0.4f);
    return data;
}

MeshData Models::orbit()
{
    // 只生成一条单位圆，画大轨道和小轨道时分别设置缩放矩阵。
    MeshData data;
    constexpr int steps = 128;
    constexpr float fullTurn = 6.283185307f;
    for (int i = 0; i < steps; ++i) {
        const float angle = fullTurn * float(i) / steps;
        data.vertices.push_back({{std::cos(angle), 0, std::sin(angle)}});
    }
    return data;
}
