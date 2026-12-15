#pragma once

#include "Core/Mesh.h"
#include "Core/Scene.h"

// 先在 CPU 求值，让曲线、插值辅助线与控制点可以同时展示。
class BezierScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    QOpenGLShaderProgram m_program;
    Mesh m_triangles;
    Mesh m_lines;
    Mesh m_dots;
};
