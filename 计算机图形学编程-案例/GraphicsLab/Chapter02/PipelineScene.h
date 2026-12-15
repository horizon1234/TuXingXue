#pragma once

#include "Core/Scene.h"
#include <QOpenGLVertexArrayObject>

// 第 2 章只在着色器里放几个常量。第 4 章再把顶点数据移进缓冲区。
class PipelineScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    enum Lesson { Clear, Point, Stripes, Triangle, Animation };
    void drawPoint(const Frame &frame);
    void drawTriangle(const Frame &frame);

    QOpenGLVertexArrayObject m_vao;
    QOpenGLShaderProgram m_point;
    QOpenGLShaderProgram m_stripes;
    QOpenGLShaderProgram m_triangle;
};
