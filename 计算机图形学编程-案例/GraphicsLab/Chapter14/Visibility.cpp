#include "EffectsScene.h"
#include <QtMath>

// 保持球体半径不变，同时改变它们在视觉空间的深度与横向位置。
void EffectsScene::drawFog(const Frame &frame)
{
    const QVector3D haze(0.67f, 0.80f, 0.90f);
    glClearColor(haze.x(), haze.y(), haze.z(), 1);
    glClear(GL_COLOR_BUFFER_BIT);
    m_effects.setUniformValue("haze", haze);
    m_effects.setUniformValue("fogStart", frame.value("start"));
    m_effects.setUniformValue("fogEnd", frame.value("end"));
    m_effects.setUniformValue("fogEnabled", frame.enabled("fog"));
    m_effects.setUniformValue("tint", 0.98f, 0.34f, 0.11f);

    for (int i = 0; i < 4; ++i) {
        const float depth = 4.0f + 2.0f * i;
        const float side = (i - 1.5f) * depth * 0.118f;
        QMatrix4x4 model;
        model.translate(side, side, -depth);
        model.scale(0.46f);
        m_effects.setUniformValue("modelView", model);
        m_sphere.draw();
    }
}

void EffectsScene::drawLayers(const Frame &frame)
{
    // 两张平面各贡献一层颜色，没有凸壳正背面混在一起的问题。
    // 将边长按深度放大，使两个圆投影后等大，便于只比较交叠区域。
    const auto disc = [this](bool nearDisc) {
        const float depth = nearDisc ? 3.0f : 4.0f;
        const float offset = nearDisc ? 0.102f : -0.102f;
        const QVector3D color = nearDisc ? QVector3D(1.0f, 0.35f, 0.14f)
                                         : QVector3D(0.09f, 0.88f, 0.97f);
        QMatrix4x4 model;
        model.translate(offset * depth, 0, -depth);
        model.scale(0.18f * depth);
        m_effects.setUniformValue("modelView", model);
        m_effects.setUniformValue("tint", color);
        m_square.draw();
    };

    m_effects.setUniformValue("opacity", frame.value("alpha"));
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    // RGB 按非预乘颜色混合。单独处理 alpha，保持不透明背景的最终 alpha 为 1。
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(frame.enabled("writeDepth") ? GL_TRUE : GL_FALSE);
    const bool nearFirst = frame.enabled("nearFirst");
    disc(nearFirst);
    disc(!nearFirst);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void EffectsScene::drawClippedRing(const Frame &frame)
{
    QMatrix4x4 model;
    model.translate(0, 0, -4);
    model.rotate(-17, 0, 0, 1);
    model.rotate(47, 1, 0, 0);
    m_effects.setUniformValue("modelView", model);
    m_effects.setUniformValue("tint", 0.14f, 0.77f, 0.82f);
    m_effects.setUniformValue("cut", frame.value("cut"));
    // 平面绕环心转动。朝相机稍微倾斜后，可以更清楚看见橙色内壁。
    const float angle = qDegreesToRadians(frame.value("tilt"));
    m_effects.setUniformValue("planeDirection", float(qCos(angle)), float(qSin(angle)));

    // 允许看见内壁时不剔除背面，法线翻转交给片段着色器中的 gl_FrontFacing。
    if (!frame.enabled("inside"))
        glEnable(GL_CULL_FACE);
    glEnable(GL_CLIP_DISTANCE0);
    m_ring.draw();
    glDisable(GL_CLIP_DISTANCE0);
    glDisable(GL_CULL_FACE);
}
