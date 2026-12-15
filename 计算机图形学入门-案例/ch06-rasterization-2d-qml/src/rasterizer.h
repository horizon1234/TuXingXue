#pragma once

#include <QColor>
#include <QImage>
#include <array>
#include <vector>

namespace Rasterizer {

// 画布坐标以中心为原点，X 向右、Y 向上。像素中心使用整数坐标。
constexpr int CanvasSize = 128;
constexpr int MinCoordinate = -64;
constexpr int MaxCoordinate = 63;

enum class Mode { Line = 0, FilledTriangle, ShadedTriangle };
struct Vertex {
    int x;
    int y;
    float intensity;
};
struct Pixel {
    int x;
    int y;
    float intensity;
    QColor color;
};
struct Step {
    // 三角形的一步是一条扫描线；直线的一步是一个采样像素。
    int y = 0;
    float left = 0;
    float right = 0;
    float leftIntensity = 1;
    float rightIntensity = 1;
    std::vector<Pixel> pixels;
};
struct Plan {
    std::vector<Step> steps;
    bool degenerate = false;
    int totalPixels = 0;
};

// 对应书中的 Interpolate；自变量为递增整数，因变量保留浮点精度。
std::vector<float> interpolate(int i0, float d0, int i1, float d1);
Plan build(Mode mode, const std::array<Vertex, 3> &vertices);
QImage render(const Plan &plan, int visibleSteps);
QColor backgroundColor();
QColor baseColor(Mode mode);
QColor shade(const QColor &color, float intensity);

} // namespace Rasterizer
