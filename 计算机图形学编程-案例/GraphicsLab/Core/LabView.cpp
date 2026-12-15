#include "LabView.h"
#include "LabRenderer.h"

LabView::LabView(QQuickItem *parent) : QQuickFramebufferObject(parent)
{
    // OpenGL 画布向上为正，Qt Quick 画布向下为正。只翻转最终显示的纹理。
    setMirrorVertically(true);
}

void LabView::setFrameState(const QVariantMap &state)
{
    if (m_state == state)
        return;
    m_state = state;
    m_frame.chapter = state.value("chapter").toInt();
    m_frame.lesson = state.value("lesson").toInt();
    m_frame.time = state.value("time").toFloat();
    m_frame.parameters = state.value("parameters").toMap();
    emit frameStateChanged();
    update();
}

QQuickFramebufferObject::Renderer *LabView::createRenderer() const
{
    auto *renderer = new LabRenderer;
    // 渲染线程不能直接改 GUI 属性。队列连接把两种通知送回 GUI 线程执行。
    auto *view = const_cast<LabView *>(this);
    connect(renderer, &LabRenderer::deviceReady, view, [view](const QString &device) {
        view->m_device = device;
        emit view->deviceChanged();
    }, Qt::QueuedConnection);
    connect(renderer, &LabRenderer::reportError, view, [view](const QString &error) {
        view->m_error = error;
        emit view->errorChanged();
    }, Qt::QueuedConnection);
    return renderer;
}
