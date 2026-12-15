#include "rasterizer.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>
#include <stdexcept>

using namespace Rasterizer;
void require(bool condition, const char *message)
{
    if (!condition) throw std::runtime_error(message);
}
std::set<std::pair<int, int>> positions(const Plan &plan)
{
    std::set<std::pair<int, int>> result;
    for (const auto &s : plan.steps) for (const auto &p : s.pixels) result.emplace(p.x, p.y);
    return result;
}
void checkLines()
{
    // 覆盖正负斜率、八个方向、水平、竖直、对角线和单点；反转端点应覆盖相同像素。
    for (int dx : {-49, -17, 0, 17, 49}) for (int dy : {-49, -17, 0, 17, 49}) {
        std::array<Vertex, 3> v{{{0, 0, .1f}, {dx, dy, .9f}, {0, 0, 0}}};
        const auto plan = build(Mode::Line, v);
        const auto points = positions(plan);
        require(plan.totalPixels == std::max(std::abs(dx), std::abs(dy)) + 1, "Line sample count");
        require(points.size() == plan.steps.size(), "Line duplicates a pixel");
        require(points.count({0, 0}) && points.count({dx, dy}), "Missing line endpoints");
        for (size_t i = 1; i < plan.steps.size(); ++i) {
            const auto &a = plan.steps[i-1].pixels[0];
            const auto &b = plan.steps[i].pixels[0];
            require(std::abs(a.x - b.x) <= 1 && std::abs(a.y - b.y) <= 1, "Disconnected line");
        }
        std::swap(v[0], v[1]);
        require(points == positions(build(Mode::Line, v)), "Endpoint reversal changes coverage");
    }
    require(interpolate(2, 4, 2, 8) == std::vector<float>{4}, "Single-value interpolation");
    const auto values = interpolate(-2, 1, 2, 3);
    require(values.size() == 5 && values.front() == 1 && values.back() == 3, "Interpolation endpoints");
}
void checkTriangles()
{
    const std::array<Vertex, 3> original{{{-22, -16, .1f}, {29, -8, .9f}, {-9, 31, .6f}}};
    const auto plan = build(Mode::ShadedTriangle, original);
    const auto actual = positions(plan);
    const auto &a = original[0]; const auto &b = original[1]; const auto &c = original[2];
    const double denominator = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
    auto barycentric = [&](int x, int y) {
        const double w0 = ((b.y - c.y) * (x - c.x) + (c.x - b.x) * (y - c.y)) / denominator;
        const double w1 = ((c.y - a.y) * (x - c.x) + (a.x - c.x) * (y - c.y)) / denominator;
        return std::array<double, 3>{w0, w1, 1 - w0 - w1};
    };
    // 用独立的重心坐标判定覆盖和插值，不复制扫描线实现。
    for (int y = -64; y <= 63; ++y) for (int x = -64; x <= 63; ++x) {
        const auto w = barycentric(x, y);
        const bool inside = *std::min_element(w.begin(), w.end()) >= -1e-8;
        require((actual.count({x, y}) != 0) == inside, "Triangle coverage disagrees with barycentric reference");
    }
    for (const auto &s : plan.steps) for (const auto &p : s.pixels) {
        const auto w = barycentric(p.x, p.y);
        const double expected = w[0] * a.intensity + w[1] * b.intensity + w[2] * c.intensity;
        require(std::abs(expected - p.intensity) < 1e-5, "Incorrect intensity interpolation");
    }
    std::array<int, 3> order{0, 1, 2};
    do {
        const std::array<Vertex, 3> shuffled{original[order[0]], original[order[1]], original[order[2]]};
        require(render(build(Mode::ShadedTriangle, shuffled), 1000) == render(plan, 1000), "Vertex order changes image");
    } while (std::next_permutation(order.begin(), order.end()));
    for (auto v : {std::array<Vertex, 3>{{{-20, -20, 1}, {20, -20, 1}, {0, 20, 1}}},
                   std::array<Vertex, 3>{{{-20, 20, 1}, {20, 20, 1}, {0, -20, 1}}}}) {
        const auto p = build(Mode::FilledTriangle, v);
        require(!p.degenerate && p.totalPixels == 841, "Flat top/bottom coverage");
        require(positions(p).size() == static_cast<size_t>(p.totalPixels), "Repeated scanline join");
        require(render(build(Mode::ShadedTriangle, v), 1000) == render(p, 1000), "Unit intensity must match solid fill");
    }
    for (auto v : {std::array<Vertex, 3>{{{-30, 0, .1f}, {0, 0, .5f}, {30, 0, 1}}},
                   std::array<Vertex, 3>{{{4, 8, .5f}, {4, 8, .5f}, {4, 8, .5f}}}}) {
        const auto p = build(Mode::ShadedTriangle, v);
        require(p.degenerate && !p.steps.empty(), "Degenerate triangle must produce finite fallback");
    }
    require(render(plan, 0).pixelColor(64, 63) == backgroundColor(), "Step zero must be blank");
    const auto firstRow = render(plan, 1);
    require(firstRow.pixelColor(a.x + 64, 63 - a.y) != backgroundColor(), "First row not rendered");
    require(firstRow.pixelColor(c.x + 64, 63 - c.y) == backgroundColor(), "Future row rendered too early");
    const std::array<Vertex, 3> outside{{{-90, 0, 1}, {90, 0, 1}, {0, 0, 1}}};
    require(render(build(Mode::Line, outside), 1000).size() == QSize(128, 128), "Canvas bounds clipping");
}
int main()
{
    try { checkLines(); checkTriangles(); }
    catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
    std::cout << "PASS: line octants, degeneracy, triangle coverage, interpolation, permutations, progression, clipping\n";
    return 0;
}
