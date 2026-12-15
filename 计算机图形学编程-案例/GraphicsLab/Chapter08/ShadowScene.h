#pragma once

#include "Core/Mesh.h"
#include "Core/Scene.h"
#include "ShadowMap.h"

// 相机与光源使用同一组模型变换。只在第二轮查询阴影，第一轮单纯写深度。
class ShadowScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    enum Lesson { Floating, LightView, Bias, Filter };
    void drawObjects(QOpenGLShaderProgram &program, float gap);
    void showDepth(const Frame &frame);

    ShadowMap m_map;
    Mesh m_floor;
    Mesh m_ring;
    Mesh m_ball;
    Mesh m_screen;
    QOpenGLShaderProgram m_light;
    QOpenGLShaderProgram m_camera;
    QOpenGLShaderProgram m_preview;
};
