#include "WaterScene.h"
#include "Chapter06/Geometry.h"

void WaterScene::initialize()
{
    if (!loadProgram(m_pool, ":/Chapter15/Pool.vert", ":/Chapter15/Pool.frag"))
        return;
    if (!loadProgram(m_surface, ":/Chapter15/Water.vert", ":/Chapter15/Water.frag"))
        return;

    // 同一块 xz 平面，平移后可作为池底，旋转后可作为远景。
    m_plane.upload({{{{-1, 0, -1}}, {{-1, 0, 1}}, {{1, 0, 1}}, {{1, 0, -1}}},
                    {0, 1, 2, 0, 2, 3}});
    m_ball.upload(makeSphere(52));
    m_ring.upload(makeTorus(64, 0.22f));
    if (!m_noise.create())
        fail(QStringLiteral("水面噪声纹理创建失败。"));
}

bool WaterScene::resizeTargets(const QSize &size)
{
    if (m_reflected && m_reflected->size() == size)
        return true;

    // 尺寸和主视口保持一致。颜色附件随后拿去做二维纹理，深度附件用于遮挡。
    using Target = QOpenGLFramebufferObject;
    m_reflected = std::make_unique<Target>(size, Target::Depth);
    m_transmitted = std::make_unique<Target>(size, Target::Depth);
    return m_reflected->isValid() && m_transmitted->isValid();
}

void WaterScene::showPass(const QOpenGLFramebufferObject &target)
{
    // 读源改为中间 FBO，写目标仍然是 Qt 的画布。原样复制便于诊断投影方向。
    const int w = target.width();
    const int h = target.height();
    glBindFramebuffer(GL_READ_FRAMEBUFFER, target.handle());
    glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

void WaterScene::draw(const Frame &frame)
{
    // Qt Quick 的离屏画布往往不是 0 号。新建 FBO 之前就记下入口处的绑定。
    GLint original = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &original);
    if (!resizeTargets(frame.size)) {
        glBindFramebuffer(GL_FRAMEBUFFER, original);
        fail(QStringLiteral("创建水面反射或透射帧缓冲失败。"));
        return;
    }

    const bool diving = frame.lesson == Caustics && frame.enabled("diving");
    const float height = frame.lesson <= Passes ? frame.value("height") : 2.0f;
    m_eye = diving ? QVector3D(0, -0.32f, 3.2f) : QVector3D(0, height, 5.4f);
    QMatrix4x4 view, projection;
    const QVector3D target(0, diving ? -1.3f : 0, 0);
    view.lookAt(m_eye, target, {0, 1, 0});
    projection.perspective(49, frame.aspect, 0.08f, 90);
    m_camera = projection * view;

    for (int unit = 0; unit < 3; ++unit)
        glBindSampler(unit, 0);
    m_noise.bind(2);

    // 三个通道使用相同大小的视口。先完成中间图，再读取它们，避免纹理反馈。
    m_reflected->bind();
    drawAbove(frame, true);
    m_transmitted->bind();
    drawBelow(frame);
    glBindFramebuffer(GL_FRAMEBUFFER, original);

    const int channel = int(frame.value("channel"));
    if (channel == 1 || channel == 2 || diving) {
        showPass(channel == 1 ? *m_reflected : *m_transmitted);
        glBindFramebuffer(GL_FRAMEBUFFER, original);
    } else {
        drawAbove(frame, false);
        drawSurface(frame);
    }

    m_noise.release(2);
    glActiveTexture(GL_TEXTURE0);
}
