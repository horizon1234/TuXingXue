#pragma once

#include "Core/Mesh.h"
#include "Core/Scene.h"

// 输入总是同一个环面。两个程序分别输出三角形条带和线条带。
class GeometryScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    bool loadGeometry(QOpenGLShaderProgram &program, const char *file);

    Mesh m_torus;
    int m_segments = 0;
    QOpenGLShaderProgram m_faces;
    QOpenGLShaderProgram m_lines;
};
