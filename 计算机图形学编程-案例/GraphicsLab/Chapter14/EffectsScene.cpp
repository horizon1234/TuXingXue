#include "EffectsScene.h"
#include "Chapter06/Geometry.h"

#include <algorithm>

void EffectsScene::initialize()
{
    // 两个程序共享顶点阶段，片段阶段分别对应帧缓冲实验与体纹理实验。
    if (!loadProgram(m_effects, ":/Chapter14/Effects.vert", ":/Chapter14/Effects.frag"))
        return;
    if (!loadProgram(m_volume, ":/Chapter14/Effects.vert", ":/Chapter14/Volume.frag"))
        return;

    m_sphere.upload(makeSphere(72));
    m_ring.upload(makeTorus(80, 0.32f));
    m_square.upload({{{{-1, -1, 0}}, {{1, -1, 0}}, {{1, 1, 0}}, {{-1, 1, 0}}},
                     {0, 1, 2, 0, 2, 3}});
    if (!m_field.create())
        fail(QStringLiteral("无法创建第 14 章的三维纹理。"));
}

void EffectsScene::draw(const Frame &frame)
{
    // 相机在原点，沿 -Z 看。按短边选取投影范围，在窄窗口也能看到完整的对象。
    const float y = 0.032f / std::min(1.0f, frame.aspect);
    const float x = y * frame.aspect;
    m_projection.setToIdentity();
    m_projection.frustum(-x, x, -y, y, 0.1f, 25.0f);

    if (frame.lesson >= Volume) {
        drawVolume(frame);
        return;
    }

    m_effects.bind();
    m_effects.setUniformValue("lesson", frame.lesson);
    m_effects.setUniformValue("projection", m_projection);
    switch (frame.lesson) {
    case Fog: drawFog(frame); break;
    case Blending: drawLayers(frame); break;
    case Clipping: drawClippedRing(frame); break;
    }
    m_effects.release();
}

void EffectsScene::drawVolume(const Frame &frame)
{
    const bool sky = frame.lesson == Clouds && !frame.enabled("dissolve");
    const bool ring = frame.enabled("ring") || frame.enabled("dissolve");
    QMatrix4x4 modelView;
    if (!sky) {
        modelView.translate(0, 0, -4);
        modelView.rotate(frame.value("yaw") + frame.time * 12, 0, 1, 0);
        modelView.rotate(ring ? 46 : 16, 1, 0, 0);
    }

    m_volume.bind();
    // 画云时让正方形铺满视口。三维物体仍使用透视投影。
    m_volume.setUniformValue("projection", sky ? QMatrix4x4() : m_projection);
    m_volume.setUniformValue("modelView", modelView);
    m_volume.setUniformValue("field", 0);
    m_volume.setUniformValue("lesson", frame.lesson);
    m_volume.setUniformValue("pattern", int(frame.value("pattern")));
    m_volume.setUniformValue("shift", frame.value("shift"));
    m_volume.setUniformValue("power", frame.value("power"));
    m_volume.setUniformValue("layers", int(frame.value("layers")));
    m_volume.setUniformValue("threshold", frame.value("threshold"));
    m_volume.setUniformValue("sky", sky);
    m_volume.setUniformValue("time", frame.time);
    m_volume.setUniformValue("aspect", frame.aspect);
    // Qt Quick 可能绑定了独立采样器，先让纹理对象本身的过滤参数生效。
    glBindSampler(0, 0);
    m_field.bind(0);
    if (sky)
        m_square.draw();
    else if (ring)
        m_ring.draw();
    else
        m_sphere.draw();
    m_field.release(0);
    m_volume.release();
}
