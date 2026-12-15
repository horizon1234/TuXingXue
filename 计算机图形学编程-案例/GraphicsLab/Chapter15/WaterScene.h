#pragma once

#include "Core/Scene.h"
#include "Core/Mesh.h"
#include "Chapter14/VolumeTexture.h"

#include <QMatrix4x4>
#include <QOpenGLFramebufferObject>
#include <memory>

// 池底与空气各渲染为一张中间图，再交给水面着色器采样。
class WaterScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    enum Lesson { Pool, Passes, Waves, Caustics };
    bool resizeTargets(const QSize &size);
    void drawAbove(const Frame &frame, bool mirror);
    void drawBelow(const Frame &frame);
    void drawSurface(const Frame &frame);
    void showPass(const QOpenGLFramebufferObject &target);

    Mesh m_plane;
    Mesh m_ball;
    Mesh m_ring;
    VolumeTexture m_noise;
    QOpenGLShaderProgram m_pool;
    QOpenGLShaderProgram m_surface;
    QVector3D m_eye;
    QMatrix4x4 m_camera;
    std::unique_ptr<QOpenGLFramebufferObject> m_reflected;
    std::unique_ptr<QOpenGLFramebufferObject> m_transmitted;
};
