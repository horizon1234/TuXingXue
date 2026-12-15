#pragma once

#include "Core/Mesh.h"
#include "Core/Scene.h"
#include <QOpenGLTexture>

// 比较修改光照用的方向与真实移动顶点。不同实验使用同一套光源和观察方向。
class DetailScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    enum Lesson { Bump, NormalMap, HeightMap };
    QOpenGLShaderProgram m_program;
    QOpenGLTexture m_map{QOpenGLTexture::Target2D};
    Mesh m_sphere;
    Mesh m_panel;
    int m_segments = 0;
};
