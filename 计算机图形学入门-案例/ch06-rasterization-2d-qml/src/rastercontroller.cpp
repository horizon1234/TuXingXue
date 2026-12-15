#include "rastercontroller.h"
#include <algorithm>
#include <cmath>

RasterController::RasterController(QObject *parent) : QObject(parent)
{
    m_playTimer.setInterval(90);
    connect(&m_playTimer, &QTimer::timeout, this, [this] {
        setVisibleSteps(m_visibleSteps + 1);
        if (m_visibleSteps >= totalSteps()) pause();
    });
    resetScene();
}

void RasterController::setMode(int mode)
{
    mode = std::clamp(mode, 0, 2);
    if (m_mode == mode) return;
    pause();
    m_mode = mode;
    if (m_mode == 0 && m_selected == 2) m_selected = 0;
    emit modeChanged();
    emit verticesChanged();
    emit selectionChanged();
    rebuild(true);
}

QVariantList RasterController::vertices() const
{
    QVariantList result;
    const int count = m_mode == 0 ? 2 : 3;
    for (int i = 0; i < count; ++i) {
        const auto &v = m_vertices[i];
        result.append(QVariantMap{{"label", QStringLiteral("P%1").arg(i)},
                                  {"x", v.x}, {"y", v.y}, {"intensity", v.intensity}});
    }
    return result;
}

void RasterController::setSelectedVertex(int index)
{
    index = std::clamp(index, 0, m_mode == 0 ? 1 : 2);
    if (m_selected == index) return;
    m_selected = index;
    emit selectionChanged();
}
void RasterController::setSelectedX(int x) { moveVertex(m_selected, x, selectedY()); }
void RasterController::setSelectedY(int y) { moveVertex(m_selected, selectedX(), y); }
void RasterController::setSelectedIntensity(double h) { setIntensity(m_selected, h); }

void RasterController::moveVertex(int index, int x, int y)
{
    if (index < 0 || index > (m_mode == 0 ? 1 : 2)) return;
    x = std::clamp(x, Rasterizer::MinCoordinate, Rasterizer::MaxCoordinate);
    y = std::clamp(y, Rasterizer::MinCoordinate, Rasterizer::MaxCoordinate);
    auto &v = m_vertices[index];
    if (v.x == x && v.y == y) return;
    pause();
    v.x = x;
    v.y = y;
    emit verticesChanged();
    emit selectionChanged();
    rebuild();
}
void RasterController::setIntensity(int index, double h)
{
    if (index < 0 || index > 2 || !std::isfinite(h)) return;
    const float value = std::clamp(static_cast<float>(h), 0.0f, 1.0f);
    if (qFuzzyCompare(m_vertices[index].intensity, value)) return;
    pause();
    m_vertices[index].intensity = value;
    emit verticesChanged();
    emit selectionChanged();
    rebuild();
}

QStringList RasterController::presetNames() const
{
    return m_mode == 0
               ? QStringList{QStringLiteral("一般斜线"), QStringLiteral("陡斜线"), QStringLiteral("水平线"),
                             QStringLiteral("竖直线"), QStringLiteral("反向端点"), QStringLiteral("重合端点")}
               : QStringList{QStringLiteral("一般三角形"), QStringLiteral("平顶三角形"), QStringLiteral("平底三角形"),
                             QStringLiteral("细长三角形"), QStringLiteral("共线顶点"), QStringLiteral("重合顶点")};
}
void RasterController::applyPreset(int index)
{
    if (index < 0 || index >= presetNames().size()) return;
    pause();
    m_vertices = {{{-46, -30, 0.18f}, {44, -12, 1.0f}, {-12, 48, 0.55f}}};
    if (m_mode == 0) {
        m_vertices[1].y = 30;
        switch (index) {
        case 1: m_vertices[0] = {-20, -48, .18f}; m_vertices[1] = {16, 48, 1}; break;
        case 2: m_vertices[0].y = m_vertices[1].y = 0; break;
        case 3: m_vertices[0] = {0, -46, .18f}; m_vertices[1] = {0, 46, 1}; break;
        case 4: std::swap(m_vertices[0], m_vertices[1]); break;
        case 5: m_vertices[0] = m_vertices[1] = {0, 0, .55f}; break;
        default: break;
        }
    } else {
        switch (index) {
        case 1: m_vertices[1].y = m_vertices[2].y = 36; break;
        case 2: m_vertices[0].y = m_vertices[1].y = -32; break;
        case 3: m_vertices[0] = {-5, -48, .18f}; m_vertices[1] = {6, -40, 1}; m_vertices[2] = {0, 48, .55f}; break;
        case 4: m_vertices[0] = {-44, -44, .18f}; m_vertices[1] = {0, 0, 1}; m_vertices[2] = {44, 44, .55f}; break;
        case 5: m_vertices.fill({0, 0, .55f}); break;
        default: break;
        }
    }
    m_selected = 0;
    emit verticesChanged();
    emit selectionChanged();
    rebuild(true);
}
void RasterController::resetScene() { applyPreset(0); }

void RasterController::rebuild(bool forceComplete)
{
    const bool wasComplete = m_visibleSteps == totalSteps();
    m_plan = Rasterizer::build(static_cast<Rasterizer::Mode>(m_mode), m_vertices);
    m_visibleSteps = forceComplete || wasComplete ? totalSteps() : std::min(m_visibleSteps, totalSteps());
    emit planChanged();
    publishFrame();
}
void RasterController::publishFrame()
{
    m_image = Rasterizer::render(m_plan, m_visibleSteps);
    emit frameChanged();
}
void RasterController::setVisibleSteps(int steps)
{
    steps = std::clamp(steps, 0, totalSteps());
    if (m_visibleSteps == steps) return;
    m_visibleSteps = steps;
    publishFrame();
}
int RasterController::visiblePixels() const
{
    int count = 0;
    for (int i = 0; i < m_visibleSteps; ++i) count += static_cast<int>(m_plan.steps[i].pixels.size());
    return count;
}
void RasterController::setPlaybackInterval(int ms)
{
    ms = std::clamp(ms, 16, 2000);
    if (ms == m_playTimer.interval()) return;
    m_playTimer.setInterval(ms);
    emit playbackIntervalChanged();
}
void RasterController::pause()
{
    if (!playing()) return;
    m_playTimer.stop();
    emit playingChanged();
}
void RasterController::togglePlayback()
{
    if (playing()) { pause(); return; }
    if (m_visibleSteps >= totalSteps()) setVisibleSteps(0);
    m_playTimer.start();
    emit playingChanged();
}
void RasterController::rewind() { pause(); setVisibleSteps(0); }
void RasterController::stepBack() { pause(); setVisibleSteps(m_visibleSteps - 1); }
void RasterController::stepForward() { pause(); setVisibleSteps(m_visibleSteps + 1); }
void RasterController::showAll() { pause(); setVisibleSteps(totalSteps()); }

QString RasterController::stepDescription() const
{
    if (m_visibleSteps == 0) return QStringLiteral("空白画布\n点击“下一步”，观察第一个像素或第一条扫描线。");
    const auto &s = m_plan.steps[m_visibleSteps - 1];
    if (m_mode == 0 || m_plan.degenerate) {
        const auto &p = s.pixels.front();
        return QStringLiteral("当前像素  (%1, %2)\n每一步沿主轴前进 1 像素。%3")
            .arg(p.x).arg(p.y).arg(m_plan.degenerate ? QStringLiteral("\n顶点没有面积，按线段绘制。") : QString());
    }
    QString text = QStringLiteral("扫描线 y = %1\nx左 = %2    x右 = %3\n本行覆盖 %4 个像素中心")
                       .arg(s.y).arg(s.left, 0, 'f', 2).arg(s.right, 0, 'f', 2).arg(s.pixels.size());
    if (m_mode == 2)
        text += QStringLiteral("\nh左 = %1    h右 = %2").arg(s.leftIntensity, 0, 'f', 2).arg(s.rightIntensity, 0, 'f', 2);
    return text;
}
QString RasterController::lesson() const
{
    if (m_mode == 0) {
        const auto &a = m_vertices[0];
        const auto &b = m_vertices[1];
        if (a.x == b.x && a.y == b.y) return QStringLiteral("两端点重合：直接绘制 1 个像素，避免除以零。");
        return std::abs(b.x - a.x) > std::abs(b.y - a.y)
                   ? QStringLiteral("|Δx| > |Δy|：沿 X 轴逐像素前进，用 Interpolate 求 Y，再取整落到像素中心。")
                   : QStringLiteral("|Δy| ≥ |Δx|：沿 Y 轴逐像素前进，用 Interpolate 求 X，避免陡线出现断点。");
    }
    if (m_plan.degenerate) return QStringLiteral("三个顶点共线或重合，面积为零。本例降级为线段；渐变模式使用线段两端的强度。");
    return m_mode == 1
               ? QStringLiteral("按 Y 排序顶点 → 沿边插值 X → 找到每行左右交点 → 填入区间中的整数像素中心。")
               : QStringLiteral("先沿三条边插值亮度 h，再沿每条扫描线插值 h。像素颜色 = 基色 × h；此处尚未计算光源。");
}
