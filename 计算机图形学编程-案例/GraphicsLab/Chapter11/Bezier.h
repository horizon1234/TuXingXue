#pragma once

#include <QVector3D>
#include <vector>

// 曲线沿一个方向取值，曲面沿两个方向取值。控制网按行存放，列号先变化。
namespace Bezier {
using Points = std::vector<QVector3D>;

Points interpolate(const Points &points, float t);
QVector3D evaluate(Points points, float t);
Points subdivide(const Points &cubic, int depth);
Points controlNet(int order, float height);
QVector3D surface(const Points &net, int order, float u, float v);
} // namespace Bezier
