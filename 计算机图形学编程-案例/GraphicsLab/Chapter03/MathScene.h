#pragma once

#include "Core/Mesh.h"
#include "Core/Scene.h"

#include <QMatrix4x4>

// 先用二维箭头看清乘法顺序，再让同一个顶点着色器处理三维相机。
class MathScene final : public Scene {
  public:
    void initialize() override;
    void draw(const Frame &frame) override;

  private:
    void render(Mesh &mesh, const QMatrix4x4 &transform, const QVector3D &tint,
                GLenum mode = GL_TRIANGLES);
    void transforms(const Frame &frame, const QMatrix4x4 &projection);
    void vectors(const Frame &frame, const QMatrix4x4 &projection);
    void camera(const Frame &frame);

    QOpenGLShaderProgram m_program;
    Mesh m_grid;
    Mesh m_circle;
    Mesh m_arrow;
    Mesh m_bar;
    Mesh m_house;
};
