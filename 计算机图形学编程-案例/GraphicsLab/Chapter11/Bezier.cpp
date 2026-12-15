#include "Bezier.h"

#include <array>

namespace Bezier {

// 一层 de Casteljau 插值。相邻两点产生一个新点，n 个点变成 n−1 个点。
Points interpolate(const Points &points, float t)
{
    Points next;
    for (size_t i = 1; i < points.size(); ++i)
        next.push_back((1 - t) * points[i - 1] + t * points[i]);
    return next;
}

QVector3D evaluate(Points points, float t)
{
    while (points.size() > 1)
        points = interpolate(points, t);
    return points.front();
}

static void split(const Points &p, int depth, Points &result)
{
    // 起点已经在结果里。只追加终点，左右两段共用的中点就不会重复。
    if (depth == 0) {
        result.push_back(p[3]);
        return;
    }

    const auto a = interpolate(p, 0.5f);
    const auto b = interpolate(a, 0.5f);
    const auto middle = 0.5f * (b[0] + b[1]);

    // 取插值三角表的左右边界，每边四个点分别定义一条三次子曲线。
    split({p[0], a[0], b[0], middle}, depth - 1, result);
    split({middle, b[1], a[2], p[3]}, depth - 1, result);
}

Points subdivide(const Points &cubic, int depth)
{
    Points result{cubic[0]};
    split(cubic, depth, result);
    return result;
}

Points controlNet(int order, float height)
{
    Points net;
    for (int j = 0; j <= order; ++j) {
        for (int i = 0; i <= order; ++i) {
            const float x = 2.0f * i / order - 1;
            const float z = 2.0f * j / order - 1;
            // 边界保持平面，二次网抬起中央一点，三次网抬起中央四点。
            const bool inside = i > 0 && i < order && j > 0 && j < order;
            net.emplace_back(x, inside ? height : 0.0f, z);
        }
    }
    return net;
}

// 同一个返回类型兼容两种次数，二次曲面的第 4 个权重固定为零。
static std::array<float, 4> weights(int order, float t)
{
    const float s = 1 - t;
    if (order == 2)
        return {s * s, 2 * s * t, t * t, 0};
    return {s * s * s, 3 * s * s * t, 3 * s * t * t, t * t * t};
}

QVector3D surface(const Points &net, int order, float u, float v)
{
    const auto bu = weights(order, u);
    const auto bv = weights(order, v);
    QVector3D point;
    for (int j = 0; j <= order; ++j) {
        for (int i = 0; i <= order; ++i)
            point += net[j * (order + 1) + i] * (bu[i] * bv[j]);
    }
    return point;
}
} // namespace Bezier
