#include "rastercanvas.h"
#include <QHoverEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

RasterCanvas::RasterCanvas(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::MiddleButton | Qt::RightButton);
    setAcceptHoverEvents(true);
    setAntialiasing(false);
    setClip(true);
}
void RasterCanvas::setController(RasterController *controller)
{
    if (m_controller == controller) return;
    if (m_controller) disconnect(m_controller, nullptr, this, nullptr);
    m_controller = controller;
    if (m_controller) {
        connect(controller, &RasterController::frameChanged, this, [this] { update(); emit hoverChanged(); });
        connect(controller, &RasterController::selectionChanged, this, [this] { update(); });
        connect(controller, &QObject::destroyed, this, [this] { m_controller = nullptr; update(); });
    }
    emit controllerChanged();
    update();
}
QRectF RasterCanvas::imageRect() const
{
    const qreal side = std::max(1.0, std::min(width() - 64, height() - 64)) * m_zoom;
    return QRectF((width() - side) / 2 + m_pan.x(), (height() - side) / 2 + m_pan.y(), side, side);
}
QPointF RasterCanvas::toScreen(qreal x, qreal y) const
{
    const QRectF rect = imageRect();
    const qreal scale = rect.width() / Rasterizer::CanvasSize;
    return rect.topLeft() + QPointF((x - Rasterizer::MinCoordinate + .5) * scale,
                                    (Rasterizer::MaxCoordinate - y + .5) * scale);
}
QPoint RasterCanvas::toCanvas(const QPointF &position) const
{
    const QRectF rect = imageRect();
    const qreal scale = rect.width() / Rasterizer::CanvasSize;
    return QPoint(qRound((position.x() - rect.left()) / scale - .5) + Rasterizer::MinCoordinate,
                  Rasterizer::MaxCoordinate - qRound((position.y() - rect.top()) / scale - .5));
}
void RasterCanvas::clampPan()
{
    const auto rect = imageRect();
    const qreal limitX = std::max(0.0, (rect.width() - width() + 64) / 2);
    const qreal limitY = std::max(0.0, (rect.height() - height() + 64) / 2);
    m_pan.setX(std::clamp(m_pan.x(), -limitX, limitX));
    m_pan.setY(std::clamp(m_pan.y(), -limitY, limitY));
}
void RasterCanvas::setZoom(qreal value)
{
    if (!std::isfinite(value)) return;
    value = std::clamp(value, 1.0, 6.0);
    if (qFuzzyCompare(value, m_zoom)) return;
    m_zoom = value;
    clampPan();
    emit zoomChanged();
    update();
}
void RasterCanvas::resetView()
{
    m_pan = {};
    setZoom(1);
    update();
}
void RasterCanvas::setShowGrid(bool value)
{
    if (value == m_showGrid) return;
    m_showGrid = value;
    emit showGridChanged();
    update();
}
void RasterCanvas::setDetailView(bool value)
{
    if (value == m_detailView) return;
    m_detailView = value;
    setAcceptedMouseButtons(value ? Qt::NoButton : Qt::LeftButton | Qt::MiddleButton | Qt::RightButton);
    setAcceptHoverEvents(!value);
    emit detailViewChanged();
    update();
}
void RasterCanvas::setFocusX(int value)
{
    if (value == m_focusX) return;
    m_focusX = value;
    emit focusChanged();
    update();
}
void RasterCanvas::setFocusY(int value)
{
    if (value == m_focusY) return;
    m_focusY = value;
    emit focusChanged();
    update();
}

void RasterCanvas::paint(QPainter *p)
{
    if (!m_controller) return;
    if (m_detailView) { paintDetail(p); return; }
    const QRectF rect = imageRect();
    const qreal cell = rect.width() / Rasterizer::CanvasSize;
    p->setRenderHint(QPainter::SmoothPixmapTransform, false);
    p->fillRect(boundingRect(), QColor("#e9edf5"));
    p->drawImage(rect, m_controller->image());
    p->save();
    p->setClipRect(rect.intersected(boundingRect()));
    if (m_showGrid && cell >= 2) {
        p->setPen(QPen(QColor(40, 65, 105, cell < 5 ? 15 : 28), 1));
        for (int i = 0; i <= Rasterizer::CanvasSize; ++i) {
            p->drawLine(QPointF(rect.left() + i * cell, rect.top()), QPointF(rect.left() + i * cell, rect.bottom()));
            p->drawLine(QPointF(rect.left(), rect.top() + i * cell), QPointF(rect.right(), rect.top() + i * cell));
        }
    }
    p->setPen(QPen(QColor("#b7c3d7"), 1, Qt::DashLine));
    p->drawLine(QPointF(toScreen(0, 0).x(), rect.top()), QPointF(toScreen(0, 0).x(), rect.bottom()));
    p->drawLine(QPointF(rect.left(), toScreen(0, 0).y()), QPointF(rect.right(), toScreen(0, 0).y()));

    const auto &vertices = m_controller->points();
    p->setRenderHint(QPainter::Antialiasing, true);
    p->setPen(QPen(QColor(71, 85, 105, 130), 1, Qt::DashLine));
    const int count = m_controller->mode() == 0 ? 2 : 3;
    for (int i = 0; i < (count == 2 ? 1 : 3); ++i) {
        const auto &a = vertices[i];
        const auto &b = vertices[(i + 1) % count];
        p->drawLine(toScreen(a.x, a.y), toScreen(b.x, b.y));
    }
    const int step = m_controller->visibleSteps();
    if (step > 0 && step < m_controller->totalSteps()) {
        const auto &s = m_controller->plan().steps[step - 1];
        p->setPen(QPen(QColor("#e29a22"), 1.5, Qt::DashLine));
        if (count == 3 && !m_controller->degenerate()) {
            const qreal y = toScreen(0, s.y).y();
            p->drawLine(QPointF(rect.left(), y), QPointF(rect.right(), y));
        }
        p->setPen(QPen(QColor("#b96b06"), 1.5));
        p->setBrush(QColor("#fff4cd"));
        p->drawEllipse(toScreen(s.left, s.y), 4, 4);
        if (s.left != s.right) p->drawEllipse(toScreen(s.right, s.y), 4, 4);
    }
    p->restore();
    p->setRenderHint(QPainter::Antialiasing, true);
    QFont font = p->font();
    font.setPixelSize(12);
    font.setBold(true);
    p->setFont(font);
    for (int i = 0; i < count; ++i) {
        const QPointF center = toScreen(vertices[i].x, vertices[i].y);
        const bool selected = i == m_controller->selectedVertex();
        p->setPen(QPen(selected ? QColor("#4166e9") : QColor("#64748b"), selected ? 3 : 2));
        p->setBrush(Qt::white);
        p->drawEllipse(center, selected ? 8 : 6, selected ? 8 : 6);
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(255, 255, 255, 235));
        p->drawRoundedRect(QRectF(center.x() + 10, center.y() - 22, 30, 20), 3, 3);
        p->setPen(QColor("#172744"));
        p->drawText(QRectF(center.x() + 11, center.y() - 22, 80, 22), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("P%1").arg(i));
    }
    p->setPen(QColor("#64748b"));
    font.setBold(false);
    font.setPixelSize(11);
    p->setFont(font);
    p->drawText(QRectF(12, height() - 25, width() - 24, 20), Qt::AlignRight,
                QStringLiteral("X →    Y ↑    坐标 −64 … 63"));
}

void RasterCanvas::paintDetail(QPainter *p)
{
    constexpr int cells = 13;
    const qreal side = std::min(width(), height());
    const qreal cell = side / cells;
    const QPointF origin((width() - side) / 2, (height() - side) / 2);
    for (int row = 0; row < cells; ++row) {
        for (int col = 0; col < cells; ++col) {
            const int x = m_focusX + col - cells / 2;
            const int y = m_focusY - row + cells / 2;
            const int ix = x - Rasterizer::MinCoordinate;
            const int iy = Rasterizer::MaxCoordinate - y;
            const bool inside = ix >= 0 && iy >= 0 && ix < Rasterizer::CanvasSize && iy < Rasterizer::CanvasSize;
            const QColor color = inside ? m_controller->image().pixelColor(ix, iy) : QColor("#d9dfeb");
            p->fillRect(QRectF(origin.x() + col * cell, origin.y() + row * cell, cell + .5, cell + .5), color);
        }
    }
    p->setPen(QPen(QColor(50, 65, 95, 55), 1));
    for (int i = 0; i <= cells; ++i) {
        p->drawLine(origin + QPointF(i * cell, 0), origin + QPointF(i * cell, side));
        p->drawLine(origin + QPointF(0, i * cell), origin + QPointF(side, i * cell));
    }
    p->setBrush(Qt::NoBrush);
    p->setPen(QPen(QColor("#e29a22"), 2));
    p->drawRect(QRectF(origin.x() + 6 * cell, origin.y() + 6 * cell, cell, cell));
}

QString RasterCanvas::pixelInfo() const
{
    if (!m_controller || !m_hoverValid) return QStringLiteral("将指针移到画布，检查像素颜色");
    const QColor color = m_controller->image().pixelColor(m_hoverX - Rasterizer::MinCoordinate,
                                                         Rasterizer::MaxCoordinate - m_hoverY);
    return QStringLiteral("(%1, %2)   RGB %3 / %4 / %5").arg(m_hoverX).arg(m_hoverY).arg(color.red()).arg(color.green()).arg(color.blue());
}
void RasterCanvas::inspect(const QPointF &position)
{
    const auto point = toCanvas(position);
    const bool valid = imageRect().contains(position) && point.x() >= Rasterizer::MinCoordinate
                       && point.x() <= Rasterizer::MaxCoordinate && point.y() >= Rasterizer::MinCoordinate
                       && point.y() <= Rasterizer::MaxCoordinate;
    if (m_hoverX == point.x() && m_hoverY == point.y() && m_hoverValid == valid) return;
    m_hoverX = point.x();
    m_hoverY = point.y();
    m_hoverValid = valid;
    emit hoverChanged();
}
void RasterCanvas::mousePressEvent(QMouseEvent *event)
{
    if (!m_controller) return;
    forceActiveFocus();
    m_dragVertex = -1;
    m_panning = false;
    m_lastPosition = event->position();
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        m_panning = true;
    } else {
        qreal best = 18;
        const int count = m_controller->mode() == 0 ? 2 : 3;
        // 重合顶点时优先拖动当前选中的点；选择卡仍可切换到其他顶点。
        for (int k = 0; k < count; ++k) {
            const int i = (m_controller->selectedVertex() + k) % count;
            const auto &v = m_controller->points()[i];
            const qreal distance = QLineF(toScreen(v.x, v.y), event->position()).length();
            if (distance < best) { best = distance; m_dragVertex = i; }
        }
        if (m_dragVertex >= 0) m_controller->setSelectedVertex(m_dragVertex);
    }
    inspect(event->position());
    event->accept();
}
void RasterCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (m_panning) {
        m_pan += event->position() - m_lastPosition;
        clampPan();
        update();
    } else if (m_dragVertex >= 0 && m_controller) {
        const QPoint point = toCanvas(event->position());
        m_controller->moveVertex(m_dragVertex, point.x(), point.y());
    }
    m_lastPosition = event->position();
    inspect(event->position());
    event->accept();
}
void RasterCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    m_dragVertex = -1;
    m_panning = false;
    event->accept();
}
void RasterCanvas::hoverMoveEvent(QHoverEvent *event) { inspect(event->position()); }
void RasterCanvas::hoverLeaveEvent(QHoverEvent *) { m_hoverValid = false; emit hoverChanged(); }
void RasterCanvas::wheelEvent(QWheelEvent *event)
{
    const QRectF before = imageRect();
    const QPointF fraction((event->position().x() - before.left()) / before.width(),
                           (event->position().y() - before.top()) / before.height());
    setZoom(m_zoom * std::pow(1.2, event->angleDelta().y() / 120.0));
    const QRectF after = imageRect();
    m_pan += event->position() - (after.topLeft() + QPointF(fraction.x() * after.width(), fraction.y() * after.height()));
    clampPan();
    inspect(event->position());
    update();
    event->accept();
}
void RasterCanvas::keyPressEvent(QKeyEvent *event)
{
    if (!m_controller || m_detailView) { event->ignore(); return; }
    const int delta = event->modifiers().testFlag(Qt::ShiftModifier) ? 8 : 1;
    switch (event->key()) {
    case Qt::Key_Left: m_controller->setSelectedX(m_controller->selectedX() - delta); break;
    case Qt::Key_Right: m_controller->setSelectedX(m_controller->selectedX() + delta); break;
    case Qt::Key_Up: m_controller->setSelectedY(m_controller->selectedY() + delta); break;
    case Qt::Key_Down: m_controller->setSelectedY(m_controller->selectedY() - delta); break;
    case Qt::Key_Space: m_controller->togglePlayback(); break;
    default: event->ignore(); return;
    }
    event->accept();
}
void RasterCanvas::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    clampPan();
    update();
}
