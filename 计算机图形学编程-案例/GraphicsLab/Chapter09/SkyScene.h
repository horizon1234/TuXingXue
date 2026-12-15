#pragma once

#include "Core/Mesh.h"
#include "Core/Scene.h"
#include <QOpenGLTexture>

// 天空盒和前景共用同一张立方体贴图，两个着色器用不同方式确定采样方向。
class SkyScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    enum Lesson { Faces, Parallax, Reflection };
    QOpenGLShaderProgram m_sky;
    QOpenGLShaderProgram m_object;
    QOpenGLTexture m_labels{QOpenGLTexture::TargetCubeMap};
    QOpenGLTexture m_sunset{QOpenGLTexture::TargetCubeMap};
    Mesh m_cube;
    Mesh m_ring;
    Mesh m_sphere;
};
