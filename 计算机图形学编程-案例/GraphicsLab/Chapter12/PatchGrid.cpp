#include "PatchGrid.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace {
// 兼容路径在 CPU 生成四边形域内的样本。边界和内部可分别设置密度。
struct Patch
{
    const PatchGrid &grid;
    const QVector2D tile;
    MeshData &output;

    Vertex sample(const QVector2D &uv) const
    {
        const auto local = Bezier::surface(grid.controls, 3, uv.x(), uv.y());
        const auto global = (tile + uv) / grid.tiles;
        const QVector3D position(2 * global.x() - 1, local.y(), 2 * global.y() - 1);
        return {position, {}, global};
    }

    QVector2D screen(const QVector2D &uv) const
    {
        // map 会自动执行透视除法。计算两点距离时可省去共同的视口平移项。
        const auto ndc = grid.mvp.map(sample(uv).position);
        return 0.5f * ndc.toVector2D() * grid.viewport;
    }

    int segments(const QVector2D &a, const QVector2D &b) const
    {
        if (grid.targetPixels <= 0)
            return grid.outer;
        const float length = screen(a).distanceToPoint(screen(b));
        return std::clamp(int(std::ceil(length / grid.targetPixels)), 2, 32);
    }

    void triangle(QVector2D a, QVector2D b, QVector2D c) const
    {
        output.vertices.insert(output.vertices.end(), {sample(a), sample(b), sample(c)});
    }

    void connect(QVector2D a, QVector2D b, int outer, int inner) const
    {
        // 外圈 N 段，内圈 M−2 段。两条平行边交替前进，优先连接进度较小的一侧。
        // 内层级恰为 2 时，内圈收缩到中心点，所有外边都连到这个点。
        const auto border = [&](int i) { return a + (b - a) * (float(i) / outer); };
        const auto row = [&](int j) {
            const auto uv = a + (b - a) * (float(j + 1) / inner);
            return uv + QVector2D(a.y() - b.y(), b.x() - a.x()) / inner;
        };
        int i = 0, j = 0;
        while (i < outer || j < inner - 2) {
            if (i < outer && (j == inner - 2 || (i + 1) * inner <= (j + 2) * outer)) {
                triangle(border(i), border(i + 1), row(j));
                ++i;
            } else {
                triangle(border(i), row(j + 1), row(j));
                ++j;
            }
        }
    }

    void generate() const
    {
        const QVector2D corners[] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}, {0, 0}};
        std::array<int, 4> edges;
        for (int i = 0; i < 4; ++i)
            edges[i] = segments(corners[i], corners[i + 1]);

        // LOD 选择较长边所需的密度。相邻补丁共用边端点，能算出一致的边界。
        const int n = grid.targetPixels > 0 ? *std::max_element(edges.begin(), edges.end()) : grid.inner;
        for (int i = 0; i < 4; ++i)
            connect(corners[i], corners[i + 1], edges[i], n);
        for (int j = 1; j < n - 1; ++j) {
            for (int i = 1; i < n - 1; ++i) {
                const QVector2D a{float(i) / n, float(j) / n};
                const QVector2D x{1.f / n, 0}, y{0, 1.f / n};
                triangle(a, a + x, a + y);
                triangle(a + x, a + x + y, a + y);
            }
        }
    }
};
} // namespace

MeshData cpuTessellate(const PatchGrid &grid)
{
    MeshData result;
    for (int j = 0; j < grid.tiles; ++j) {
        for (int i = 0; i < grid.tiles; ++i)
            Patch{grid, {float(i), float(j)}, result}.generate();
    }
    return result;
}
