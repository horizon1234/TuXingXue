#include "Diagram.h"

#include <cmath>

namespace {
// 一个四边形拆成两个三角形。颜色用于区分房屋的各个平面，无需在本章引入光照。
void quad(MeshData &data, QVector3D a, QVector3D b, QVector3D c, QVector3D d,
          QVector3D color = {1, 1, 1})
{
    for (const auto &point : {a, b, c, a, c, d})
        data.vertices.push_back({point, {0, 0, 1}, {}, color});
}
} // namespace

MeshData Diagram::grid()
{
    MeshData data;
    // 每条线由两个端点定义。中心两轴较亮，其他线每隔一个世界单位出现。
    constexpr int extent = 12;
    for (int i = -extent; i <= extent; ++i) {
        const float t = float(i);
        const QVector3D color = i == 0 ? QVector3D(0.37f, 0.49f, 0.62f) : QVector3D(0.13f, 0.20f, 0.30f);
        for (const QVector3D &point : {QVector3D(-extent, t, 0), QVector3D(extent, t, 0),
                                       QVector3D(t, -extent, 0), QVector3D(t, extent, 0)})
            data.vertices.push_back({point, {0, 0, 1}, {}, color});
    }
    return data;
}

MeshData Diagram::circle()
{
    // 顺次取圆周上 192 个点。以 GL_LINES 两两成对连接，留下等长的间隙。
    constexpr int steps = 192;
    constexpr float fullTurn = 6.283185307f;
    MeshData data;
    for (int i = 0; i < steps; ++i) {
        const float angle = fullTurn * float(i) / steps;
        data.vertices.push_back({{std::cos(angle), std::sin(angle), 0}});
    }
    return data;
}

MeshData Diagram::arrow()
{
    MeshData data;
    quad(data, {0, -0.06f, 0}, {0.72f, -0.06f, 0}, {0.72f, 0.06f, 0}, {0, 0.06f, 0});
    // 箭尖正是手算用的 P = (1, 0)，箭尾在局部原点。
    data.vertices.push_back({{0.72f, -0.19f, 0}});
    data.vertices.push_back({{1, 0, 0}});
    data.vertices.push_back({{0.72f, 0.19f, 0}});
    return data;
}

MeshData Diagram::bar()
{
    MeshData data;
    // 水平矩形可拉伸或旋转，不受显卡线宽上限影响。
    quad(data, {0, -0.5f, 0}, {1, -0.5f, 0}, {1, 0.5f, 0}, {0, 0.5f, 0});
    return data;
}

MeshData Diagram::house()
{
    MeshData data;
    // 正面位于 z = 0，墙宽 2。实验只比较这两个正面的像宽，排除侧墙透视的干扰。
    for (float z : {0.0f, -1.6f}) {
        quad(data, {-1, 0, z}, {1, 0, z}, {1, 1.5f, z}, {-1, 1.5f, z});
        data.vertices.push_back({{-1, 1.5f, z}});
        data.vertices.push_back({{1, 1.5f, z}});
        data.vertices.push_back({{0, 2.25f, z}});
    }
    for (float x : {-1.0f, 1.0f}) {
        quad(data, {x, 0, 0}, {x, 0, -1.6f}, {x, 1.5f, -1.6f}, {x, 1.5f, 0}, {0.58f, 0.64f, 0.72f});
        quad(data, {x, 1.5f, 0}, {x, 1.5f, -1.6f}, {0, 2.25f, -1.6f}, {0, 2.25f, 0},
             {0.37f, 0.45f, 0.57f});
    }
    // 门窗向前错开少许，防止与正墙同时竞争同一个深度。
    quad(data, {-0.70f, 0, 0.005f}, {-0.1f, 0, 0.005f}, {-0.1f, 1, 0.005f}, {-0.70f, 1, 0.005f},
         {0.18f, 0.26f, 0.40f});
    quad(data, {0.21f, 0.60f, 0.005f}, {0.74f, 0.60f, 0.005f}, {0.74f, 1.13f, 0.005f},
         {0.21f, 1.13f, 0.005f}, {0.23f, 0.34f, 0.5f});
    return data;
}
