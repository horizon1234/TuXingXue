#pragma once

#include "Core/Scene.h"
#include <QOpenGLFunctions_4_3_Core>
#include <QOpenGLTexture>
#include <QOpenGLVertexArrayObject>

// 计算程序写纹理，显示程序画全屏三角形。旧驱动把同一套求交运算放到片段阶段。
class TraceScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    void setParameters(QOpenGLShaderProgram &program, const Frame &frame, const QSize &size);
    void dispatch(const Frame &frame, const QSize &size);

    QOpenGLFunctions_4_3_Core *m_compute = nullptr; // 由当前上下文管理
    QOpenGLShaderProgram m_kernel;
    QOpenGLShaderProgram m_screen;
    QOpenGLVertexArrayObject m_vao;
    QOpenGLTexture m_image{QOpenGLTexture::Target2D};
};
