#pragma once

#include "rastercontroller.h"
#include <QQuickPaintedItem>

// QPainter 只负责显示已有像素、网格和交互标记；图形的覆盖和着色均由 Rasterizer 决定。
class RasterCanvas : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(RasterController *controller READ controller WRITE setController NOTIFY controllerChanged)
    Q_PROPERTY(qreal zoom READ zoom WRITE setZoom NOTIFY zoomChanged)
    Q_PROPERTY(bool showGrid READ showGrid WRITE setShowGrid NOTIFY showGridChanged)
    Q_PROPERTY(bool detailView READ detailView WRITE setDetailView NOTIFY detailViewChanged)
    Q_PROPERTY(int focusX READ focusX WRITE setFocusX NOTIFY focusChanged)
    Q_PROPERTY(int focusY READ focusY WRITE setFocusY NOTIFY focusChanged)
    Q_PROPERTY(int hoverX READ hoverX NOTIFY hoverChanged)
    Q_PROPERTY(int hoverY READ hoverY NOTIFY hoverChanged)
    Q_PROPERTY(bool hoverValid READ hoverValid NOTIFY hoverChanged)
    Q_PROPERTY(QString pixelInfo READ pixelInfo NOTIFY hoverChanged)
public:
    explicit RasterCanvas(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;
    RasterController *controller() const { return m_controller; }
    void setController(RasterController *controller);
    qreal zoom() const { return m_zoom; }
    void setZoom(qreal value);
    bool showGrid() const { return m_showGrid; }
    void setShowGrid(bool value);
    bool detailView() const { return m_detailView; }
    void setDetailView(bool value);
    int focusX() const { return m_focusX; }
    int focusY() const { return m_focusY; }
    void setFocusX(int value);
    void setFocusY(int value);
    int hoverX() const { return m_hoverX; }
    int hoverY() const { return m_hoverY; }
    bool hoverValid() const { return m_hoverValid; }
    QString pixelInfo() const;
    Q_INVOKABLE void resetView();
signals:
    void controllerChanged();
    void zoomChanged();
    void showGridChanged();
    void detailViewChanged();
    void focusChanged();
    void hoverChanged();
protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void hoverMoveEvent(QHoverEvent *event) override;
    void hoverLeaveEvent(QHoverEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
private:
    QRectF imageRect() const;
    QPointF toScreen(qreal x, qreal y) const;
    QPoint toCanvas(const QPointF &position) const;
    void inspect(const QPointF &position);
    void clampPan();
    void paintDetail(QPainter *painter);
    RasterController *m_controller = nullptr;
    qreal m_zoom = 1;
    QPointF m_pan;
    QPointF m_lastPosition;
    int m_dragVertex = -1;
    bool m_panning = false;
    bool m_showGrid = true;
    bool m_detailView = false;
    int m_focusX = 0;
    int m_focusY = 0;
    int m_hoverX = 0;
    int m_hoverY = 0;
    bool m_hoverValid = false;
};
