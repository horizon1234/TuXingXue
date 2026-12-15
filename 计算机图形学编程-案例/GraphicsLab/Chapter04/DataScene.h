#pragma once

#include "Core/Mesh.h"
#include "Core/Scene.h"

#include <QMatrix4x4>

// 分别对照每个顶点、每次绘制、每个实例和父子节点的数据来源。
class DataScene final : public Scene {
  public:
    void initialize() override;
    void draw(const Frame &frame) override;

  private:
    void drawMesh(Mesh &mesh, const QMatrix4x4 &mvp, const QVector3D &tint, int colorMode = 1,
                  GLenum mode = GL_TRIANGLES);
    void attributes(const Frame &frame, const QMatrix4x4 &camera);
    void visibility(const Frame &frame, const QMatrix4x4 &camera);
    void instances(const Frame &frame);
    void hierarchy(const Frame &frame);

    Mesh m_cube;
    Mesh m_pyramid;
    Mesh m_orbit;
    QOpenGLShaderProgram m_attributes;
    QOpenGLShaderProgram m_instances;
};
