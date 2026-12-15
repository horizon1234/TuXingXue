#pragma once

#include "Core/Mesh.h"
#include "Core/Scene.h"

#include <QOpenGLTexture>

// 章内的对照实验共用一台相机。把同一张网格分别画进左右两个视口，
// 可保证两幅图中物体与光源、相机的相对位置完全相同。
class LightingScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    QOpenGLShaderProgram m_program;
    QOpenGLTexture m_pattern{QOpenGLTexture::Target2D};
    Mesh m_sphere;
    Mesh m_torus;
    Mesh m_coarseTorus;   // 减少顶点，放大 Gouraud 着色容易漏掉小高光的问题。
};
