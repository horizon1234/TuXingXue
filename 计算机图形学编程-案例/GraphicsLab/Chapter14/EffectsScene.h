#pragma once

#include "Core/Scene.h"
#include "Core/Mesh.h"
#include "VolumeTexture.h"

#include <QMatrix4x4>

// 前三个实验改变图元、片段和帧缓冲的处理方式。后三个实验用同一张体纹理。
class EffectsScene final : public Scene
{
public:
    void initialize() override;
    void draw(const Frame &frame) override;

private:
    enum Lesson { Fog, Blending, Clipping, Volume, Materials, Clouds };

    void drawFog(const Frame &frame);
    void drawLayers(const Frame &frame);
    void drawClippedRing(const Frame &frame);
    void drawVolume(const Frame &frame);

    QOpenGLShaderProgram m_effects;
    QOpenGLShaderProgram m_volume;
    QMatrix4x4 m_projection;
    Mesh m_sphere;
    Mesh m_ring;
    Mesh m_square;
    VolumeTexture m_field;
};
