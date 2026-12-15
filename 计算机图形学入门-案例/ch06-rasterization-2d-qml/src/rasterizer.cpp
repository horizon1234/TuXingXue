#include "rasterizer.h"

#include <algorithm>
#include <cmath>

namespace Rasterizer {
QColor backgroundColor() { return QColor("#f5f7fc"); }
QColor baseColor(Mode mode)
{
    return mode == Mode::Line ? QColor("#4166e9") : QColor("#16b49b");
}
QColor shade(const QColor &color, float intensity)
{
    intensity = std::clamp(intensity, 0.0f, 1.0f);
    return QColor(qRound(color.red() * intensity),
                  qRound(color.green() * intensity),
                  qRound(color.blue() * intensity));
}

std::vector<float> interpolate(int i0, float d0, int i1, float d1)
{
    if (i1 < i0) return {};
    if (i0 == i1) return {d0}; // 同一点，避免除零。
    std::vector<float> values;
    values.reserve(i1 - i0 + 1);
    const float slope = (d1 - d0) / static_cast<float>(i1 - i0);
    for (int i = i0; i <= i1; ++i)
        values.push_back(d0 + (i - i0) * slope);
    return values;
}

namespace {
Plan line(Vertex a, Vertex b, Mode mode)
{
    Plan result;
    const bool horizontal = std::abs(b.x - a.x) > std::abs(b.y - a.y);
    if ((horizontal && a.x > b.x) || (!horizontal && a.y > b.y))
        std::swap(a, b);
    const int begin = horizontal ? a.x : a.y;
    const int end = horizontal ? b.x : b.y;
    const auto coordinates = interpolate(begin, horizontal ? a.y : a.x,
                                         end, horizontal ? b.y : b.x);
    const auto intensities = interpolate(begin, a.intensity, end, b.intensity);
    for (int i = begin; i <= end; ++i) {
        const int other = qRound(coordinates[i - begin]);
        const int x = horizontal ? i : other;
        const int y = horizontal ? other : i;
        const float h = mode == Mode::ShadedTriangle ? intensities[i - begin] : 1;
        Step step;
        step.y = y;
        step.left = step.right = x;
        step.leftIntensity = step.rightIntensity = h;
        step.pixels.push_back({x, y, h, shade(baseColor(mode), h)});
        result.steps.push_back(std::move(step));
    }
    result.totalPixels = static_cast<int>(result.steps.size());
    return result;
}

std::vector<float> joinShortEdges(std::vector<float> first, const std::vector<float> &second)
{
    // 两段共享中间顶点，只保留一次；同时支持平顶、平底三角形。
    first.pop_back();
    first.insert(first.end(), second.begin(), second.end());
    return first;
}
} // namespace

Plan build(Mode mode, const std::array<Vertex, 3> &vertices)
{
    if (mode == Mode::Line) return line(vertices[0], vertices[1], mode);
    auto v = vertices;
    std::sort(v.begin(), v.end(), [](const Vertex &a, const Vertex &b) {
        return a.y != b.y ? a.y < b.y : a.x < b.x;
    });
    const int area = (v[1].x - v[0].x) * (v[2].y - v[0].y)
                     - (v[2].x - v[0].x) * (v[1].y - v[0].y);
    if (area == 0) {
        // 没有面积时降级为线段；水平共线时排序的 X 次序保证端点正确。
        Plan result = line(v[0], v[2], mode);
        result.degenerate = true;
        return result;
    }

    const auto xLong = interpolate(v[0].y, v[0].x, v[2].y, v[2].x);
    const auto hLong = interpolate(v[0].y, v[0].intensity, v[2].y, v[2].intensity);
    const auto xShort = joinShortEdges(interpolate(v[0].y, v[0].x, v[1].y, v[1].x),
                                      interpolate(v[1].y, v[1].x, v[2].y, v[2].x));
    const auto hShort = joinShortEdges(interpolate(v[0].y, v[0].intensity, v[1].y, v[1].intensity),
                                      interpolate(v[1].y, v[1].intensity, v[2].y, v[2].intensity));
    Plan result;
    for (int y = v[0].y; y <= v[2].y; ++y) {
        const int i = y - v[0].y;
        Step step;
        step.y = y;
        // 端点强度必须随对应几何端点一起交换。
        const bool longIsLeft = xLong[i] <= xShort[i];
        step.left = longIsLeft ? xLong[i] : xShort[i];
        step.right = longIsLeft ? xShort[i] : xLong[i];
        step.leftIntensity = longIsLeft ? hLong[i] : hShort[i];
        step.rightIntensity = longIsLeft ? hShort[i] : hLong[i];
        // 用落在连续区间内的整数像素中心覆盖三角形，避免先取整交点后移动几何边缘。
        const int firstX = static_cast<int>(std::ceil(step.left - 1e-5f));
        const int lastX = static_cast<int>(std::floor(step.right + 1e-5f));
        for (int x = firstX; x <= lastX; ++x) {
            const float t = step.right - step.left > 1e-5f
                                ? (x - step.left) / (step.right - step.left) : 0;
            const float h = mode == Mode::ShadedTriangle
                                ? step.leftIntensity + t * (step.rightIntensity - step.leftIntensity) : 1;
            step.pixels.push_back({x, y, h, shade(baseColor(mode), h)});
        }
        result.totalPixels += static_cast<int>(step.pixels.size());
        result.steps.push_back(std::move(step));
    }
    return result;
}

QImage render(const Plan &plan, int visibleSteps)
{
    QImage image(CanvasSize, CanvasSize, QImage::Format_RGB32);
    image.fill(backgroundColor());
    const int count = std::clamp(visibleSteps, 0, static_cast<int>(plan.steps.size()));
    for (int i = 0; i < count; ++i) {
        for (const Pixel &p : plan.steps[i].pixels) {
            const int column = p.x - MinCoordinate;
            const int row = MaxCoordinate - p.y;
            if (column >= 0 && column < CanvasSize && row >= 0 && row < CanvasSize)
                reinterpret_cast<QRgb *>(image.scanLine(row))[column] = p.color.rgb();
        }
    }
    return image;
}
} // namespace Rasterizer
