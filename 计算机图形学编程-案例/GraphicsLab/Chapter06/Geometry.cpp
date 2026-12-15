#include "Geometry.h"

#include <cmath>

namespace {
constexpr float pi = 3.14159265f;

// 让缝两侧的位置完全重合。最后一列的 u 仍然保留终点值，以便插值。
float turn(int i, int segments)
{
    return i == segments ? 0.0f : 2.0f * pi * i / segments;
}

// 先生成一张规则网格的连接关系，随后给每个节点填入球面或环面坐标。
MeshData makeGrid(int segments, bool hasPoles)
{
    MeshData mesh;
    const unsigned int stride = segments + 1;
    mesh.vertices.reserve(stride * stride);
    mesh.indices.reserve(6 * segments * segments);

    // a、b 在下排，c、d 在上排。两枚三角形共用 b 到 c 这条边。
    for (int row = 0; row < segments; ++row) {
        for (int column = 0; column < segments; ++column) {
            const unsigned int a = row * stride + column;
            const unsigned int b = a + 1;
            const unsigned int c = a + stride;
            const unsigned int d = c + 1;

            // 球面首排 a、b 重合，末排 c、d 重合。跳过这些面积为零的三角形。
            if (!hasPoles || row != 0)
                mesh.indices.insert(mesh.indices.end(), {a, b, c});
            if (!hasPoles || row != segments - 1)
                mesh.indices.insert(mesh.indices.end(), {b, d, c});
        }
    }
    return mesh;
}
} // namespace

MeshData makeSphere(int segments)
{
    if (segments < 3)
        return {};

    MeshData mesh = makeGrid(segments, true);
    for (int row = 0; row <= segments; ++row) {
        const float v = float(row) / segments;
        const float latitude = pi * (v - 0.5f);
        const float y = std::sin(latitude);
        const float radius = (row == 0 || row == segments) ? 0.0f : std::cos(latitude);

        // 从 +X 绕 Y 转向 −Z。沿 u、v 的切向量叉乘后正好朝外。
        for (int column = 0; column <= segments; ++column) {
            const float u = float(column) / segments;
            const float angle = turn(column, segments);
            const QVector3D point(radius * std::cos(angle), y, -radius * std::sin(angle));

            // 球心在原点且半径为 1，位置向量就可以当作单位法线。
            mesh.vertices.push_back({point, point, {u, v}});
        }
    }
    return mesh;
}

MeshData makeTorus(int segments, float tubeRadius)
{
    const float majorRadius = 0.7f;
    if (segments < 3 || tubeRadius <= 0.0f || tubeRadius >= majorRadius)
        return {};

    MeshData mesh = makeGrid(segments, false);
    for (int row = 0; row <= segments; ++row) {
        const float v = float(row) / segments;
        const float crossAngle = turn(row, segments);

        for (int column = 0; column <= segments; ++column) {
            const float u = float(column) / segments;
            const float angle = turn(column, segments);
            const QVector3D radial(std::cos(angle), 0, -std::sin(angle));

            // 在截面的局部坐标系中，横轴指向环外，纵轴向上。
            const QVector3D center = majorRadius * radial;
            const QVector3D normal = std::cos(crossAngle) * radial
                                   + QVector3D(0, std::sin(crossAngle), 0);
            const QVector3D point = center + tubeRadius * normal;

            // 沿着较长的主圆重复两次图样，减轻横向拉伸。
            mesh.vertices.push_back({point, normal, {2.0f * u, v}});
        }
    }
    return mesh;
}
