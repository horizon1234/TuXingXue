#pragma once

#include "Core/Mesh.h"
#include "Core/Scene.h"

#include <QOpenGLTexture>

// 硬件路径上传补丁。兼容路径上传已经分割好的三角形。
class TessellationScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    void submit(int instances, bool edges);
    QOpenGLShaderProgram m_program;
    QOpenGLTexture m_heightMap{QOpenGLTexture::Target2D};
    Mesh m_mesh;
    bool m_hardware = false;
};
