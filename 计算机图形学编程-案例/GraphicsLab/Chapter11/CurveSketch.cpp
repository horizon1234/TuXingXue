#include "Sketch.h"

namespace Sketch {
namespace {
const QVector3D cyan{0.20f, 0.88f, 0.90f};
const QVector3D gold{1, 0.68f, 0.20f};
const QVector3D lilac{0.70f, 0.52f, 1};
const QVector3D gray{0.58f, 0.68f, 0.83f};

Vertex colored(QVector3D position, QVector3D color)
{
    return {position, {}, {}, color};
}

void stroke(Drawing &drawing, const Bezier::Points &points, QVector3D color, float radius)
{
    // 宽线在不同显卡上的支持范围不同。将每段线沿垂线各扩展一个半宽。
    for (size_t i = 1; i < points.size(); ++i) {
        const auto a = points[i - 1];
        const auto b = points[i];
        const auto edge = b - a;
        const auto offset = QVector3D(-edge.y(), edge.x(), 0).normalized() * radius;
        for (const auto p : {a + offset, a - offset, b + offset, a - offset, b - offset, b + offset})
            drawing.triangles.vertices.push_back(colored(p, color));
    }
}

void controls(Drawing &drawing, const Bezier::Points &points, QVector3D color)
{
    stroke(drawing, points, color, 0.008f);
    for (auto p : points)
        drawing.dots.vertices.push_back(colored(p, color));
}

void grid(Drawing &drawing)
{
    for (int i = -5; i <= 5; ++i) {
        const auto ink = i == 0 ? QVector3D(0.23f, 0.32f, 0.48f) : QVector3D(0.11f, 0.18f, 0.28f);
        const float v = i * 0.5f;
        for (float end : {-2.5f, 2.5f})
            drawing.lines.vertices.push_back(colored({v, end, 0}, ink));
        for (float end : {-2.5f, 2.5f})
            drawing.lines.vertices.push_back(colored({end, v, 0}, ink));
    }
}
} // namespace

Drawing curve(const Frame &frame)
{
    Drawing drawing;
    grid(drawing);
    const float height = frame.value("height");
    Bezier::Points points{{-2, -1, 0}, {0, height, 0}, {2, -1, 0}};
    if (frame.lesson != 0)
        points = {{-2, -1, 0}, {-1, height, 0}, {1, -height, 0}, {2, 1, 0}};

    if (frame.enabled("net"))
        controls(drawing, points, gray);

    // 密集采样的青色折线作参考。另一条折线只连接二分得到的端点。
    Bezier::Points reference;
    for (int i = 0; i <= 128; ++i)
        reference.push_back(Bezier::evaluate(points, i / 128.0f));
    stroke(drawing, reference, cyan, 0.018f);

    if (frame.lesson == 2) {
        const auto knots = Bezier::subdivide(points, int(frame.value("depth")));
        controls(drawing, knots, gold);
        return drawing;
    }

    const float t = frame.value("t");
    while (points.size() > 1) {
        points = Bezier::interpolate(points, t);
        if (frame.enabled("steps") && points.size() > 1)
            controls(drawing, points, points.size() == 2 ? gold : lilac);
    }
    // 最后绘制白点，t 取 0 或 1 时它会恰好覆盖相应的端点。
    drawing.dots.vertices.push_back(colored(points.front(), {1, 1, 1}));
    return drawing;
}
} // namespace Sketch
