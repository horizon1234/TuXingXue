#pragma once

#include <QOpenGLContext>
#include <QQuickWindow>
#include <QSurfaceFormat>

// 先建立应用对象，再用一次短生命周期的上下文探测驱动。在第一个 QQuickWindow
// 创建前确定 Core 版本。较老的设备仍能学习基本管线和兼容实验。
inline void configureGraphics()
{
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setVersion(3, 3);

    if (!qEnvironmentVariableIntValue("LAB_COMPAT")) {
        for (const auto &version : {qMakePair(4, 3), qMakePair(4, 0)}) {
            QSurfaceFormat request = format;
            request.setVersion(version.first, version.second);
            QOpenGLContext probe;
            probe.setFormat(request);
            if (probe.create() && probe.format().version() >= version) {
                format = request;
                break;
            }
        }
    }
    QSurfaceFormat::setDefaultFormat(format);
}
