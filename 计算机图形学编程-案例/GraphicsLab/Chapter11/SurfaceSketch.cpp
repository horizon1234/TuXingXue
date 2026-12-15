#include "Sketch.h"

namespace Sketch {
Drawing surface(const Frame &frame)
{
    Drawing drawing;
    const int order = frame.enabled("cubic") ? 3 : 2;
    const auto net = Bezier::controlNet(order, frame.value("height"));
    const int divisions = int(frame.value("divisions"));

    // 顶点颜色编码高度。相邻的两排采样点构成一排小四边形。
    auto &mesh = drawing.triangles;
    for (int j = 0; j <= divisions; ++j) {
        for (int i = 0; i <= divisions; ++i) {
            const float u = float(i) / divisions;
            const float v = float(j) / divisions;
            const auto point = Bezier::surface(net, order, u, v);
            const auto color = QVector3D(0.14f, 0.69f, 0.93f)
                               + point.y() * QVector3D(0.48f, 0.20f, -0.39f);
            mesh.vertices.push_back({point, {}, {}, color});
            if (i == divisions || j == divisions)
                continue;
            const unsigned int a = j * (divisions + 1) + i;
            const unsigned int b = a + divisions + 1;
            mesh.indices.insert(mesh.indices.end(), {a, b, a + 1, b, b + 1, a + 1});
        }
    }

    if (frame.enabled("net")) {
        // 使用橙色表示控制点。它们独立于用于实际渲染的采样点。
        const auto marker = [&](int k) {
            return Vertex{net[k], {}, {}, {1, 0.62f, 0.16f}};
        };
        for (int j = 0; j <= order; ++j) {
            for (int i = 0; i <= order; ++i) {
                const int k = j * (order + 1) + i;
                drawing.dots.vertices.push_back(marker(k));
                auto &edges = drawing.lines.vertices;
                if (i < order)
                    edges.insert(edges.end(), {marker(k), marker(k + 1)});
                if (j < order)
                    edges.insert(edges.end(), {marker(k), marker(k + order + 1)});
            }
        }
    }
    return drawing;
}
} // namespace Sketch
