#pragma once

#include "Core/Mesh.h"
#include "Core/Scene.h"
#include "TextureSampler.h"

// 用四棱锥学习如何给一面分配 UV，用两片三角形拼出的平面隔离采样问题。
class TextureScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    QOpenGLShaderProgram m_program;
    TextureSampler m_sampler;
    Mesh m_pyramid;
    Mesh m_board;
};
