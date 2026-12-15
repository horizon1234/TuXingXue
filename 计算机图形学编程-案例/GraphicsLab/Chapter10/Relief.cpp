#include "Relief.h"

#include <cmath>

MeshData Relief::grid(int segments)
{
    // 面板位于 XY 平面。+U 沿 +X，+V 沿 +Y，未置换时的法线为 +Z。
    MeshData result;
    for (int y = 0; y <= segments; ++y) {
        for (int x = 0; x <= segments; ++x) {
            const float u = float(x) / segments;
            const float v = float(y) / segments;
            result.vertices.push_back({{2 * u - 1, 2 * v - 1, 0}, {0, 0, 1}, {u, v}});
            if (x == segments || y == segments)
                continue;

            // a、b 位于本行，c、d 位于下一行。按逆时针绕序形成两个三角形。
            const unsigned a = y * (segments + 1) + x;
            const unsigned b = a + 1, c = a + segments + 1, d = c + 1;
            result.indices.insert(result.indices.end(), {a, b, c, b, d, c});
        }
    }
    return result;
}

namespace {
float height(float u, float v)
{
    // 用周期函数构建编织纹样。整数倍频率保证相邻重复单元的边缘相接。
    constexpr float turn = 6.283185307f;
    const float a = turn * (4 * u + 0.14f * std::sin(turn * 3 * v));
    const float b = turn * (4 * v - 0.14f * std::sin(turn * 3 * u));
    return 0.5f + 0.35f * std::cos(a) * std::cos(b) + 0.15f * std::sin(a + b);
}
} // namespace

QImage Relief::surfaceMap()
{
    constexpr int size = 256;
    constexpr float step = 1.0f / size;
    constexpr float amplitude = 0.2f;
    QImage map(size, size, QImage::Format_RGBA8888);
    for (int row = 0; row < size; ++row) {
        auto *out = map.scanLine(row);
        for (int col = 0; col < size; ++col) {
            const float u = (col + 0.5f) * step;
            const float v = (row + 0.5f) * step;
            // 中心差分。面板宽高各 2，相邻两个采样点之间的实际间隔是 4 × step。
            const float dx = (height(u + step, v) - height(u - step, v)) / (4 * step);
            const float dy = (height(u, v + step) - height(u, v - step)) / (4 * step);
            const QVector3D n = QVector3D(-amplitude * dx, -amplitude * dy, 1).normalized();

            // RGB 存切线空间法线。A 存独立高度数据，用于顶点阶段。
            *out++ = uchar(std::lround(127.5f * (n.x() + 1)));
            *out++ = uchar(std::lround(127.5f * (n.y() + 1)));
            *out++ = uchar(std::lround(127.5f * (n.z() + 1)));
            *out++ = uchar(std::lround(255 * height(u, v)));
        }
    }
    return map;
}
