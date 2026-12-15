#pragma once

#include "Scene.h"

#include <QQuickFramebufferObject>
#include <memory>

// 这个对象由 Qt Quick 在渲染线程创建、使用和释放。OpenGL 对象也跟随它。
class LabRenderer final : public QObject, public QQuickFramebufferObject::Renderer,
                          protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT

public:
    void synchronize(QQuickFramebufferObject *item) override;
    void render() override;
    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override;

signals:
    void deviceReady(const QString &device);
    void reportError(const QString &message);

private:
    void beginFrame();
    void reportDevice();
    void showError(const QString &message);

    Frame m_frame;
    int m_loadedChapter = -1;
    std::unique_ptr<Scene> m_scene;
    QString m_error;
};
