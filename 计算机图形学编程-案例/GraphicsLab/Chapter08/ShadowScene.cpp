#include "ShadowScene.h"

#include "Chapter06/Geometry.h"
#include <QMatrix4x4>
#include <QtMath>
#include <algorithm>

void ShadowScene::initialize()
{
    if (!loadProgram(m_light, ":/Chapter08/Depth.vert", ":/Chapter08/Depth.frag")
        || !loadProgram(m_camera, ":/Chapter08/Shadow.vert", ":/Chapter08/Shadow.frag")
        || !loadProgram(m_preview, ":/Chapter08/Preview.vert", ":/Chapter08/Preview.frag"))
        return;

    const QVector3D up(0, 1, 0);
    m_floor.upload({{{{-3, 0, 3}, up}, {{3, 0, 3}, up},
                      {{3, 0, -3}, up}, {{-3, 0, -3}, up}}, {0, 1, 2, 0, 2, 3}});
    m_screen.upload({{{{-1, -1, 0}}, {{1, -1, 0}}, {{1, 1, 0}}, {{-1, 1, 0}}},
                     {0, 1, 2, 0, 2, 3}});
    m_ring.upload(makeTorus(80, 0.23f));
    m_ball.upload(makeSphere(48));
}

void ShadowScene::drawObjects(QOpenGLShaderProgram &program, float gap)
{
    // 位置、半径、地面高度只写一次，确保写入深度与查询深度时几何完全重合。
    auto submit = [&](Mesh &mesh, const QMatrix4x4 &model, int material) {
        program.setUniformValue("model", model);
        if (&program == &m_camera)
            program.setUniformValue("material", material);
        mesh.draw();
    };

    submit(m_floor, {}, 0);
    QMatrix4x4 ring;
    ring.translate(-0.6f, gap + 0.23f, -0.25f);
    submit(m_ring, ring, 1);
    QMatrix4x4 ball;
    ball.translate(1.18f, 0.58f, 0.38f);
    ball.scale(0.58f);
    submit(m_ball, ball, 2);
}

void ShadowScene::showDepth(const Frame &frame)
{
    // 等比例显示正方形纹理，避免误以为深度图本身随窗口拉伸。
    const int side = std::min(frame.size.width(), frame.size.height());
    glViewport((frame.size.width() - side) / 2, (frame.size.height() - side) / 2, side, side);
    m_preview.bind();
    m_preview.setUniformValue("depthMap", 0);
    m_screen.draw();
    m_preview.release();
    glViewport(0, 0, frame.size.width(), frame.size.height());
}

void ShadowScene::draw(const Frame &frame)
{
    const float angle = qDegreesToRadians(frame.value("angle"));
    const QVector3D light(std::sin(angle), 1.25f, std::cos(angle));
    QMatrix4x4 lightVP;
    // 定向光的光线彼此平行，用正射投影收纳宽 9 个世界单位的区域。
    lightVP.ortho(-4.5f, 4.5f, -4.5f, 4.5f, 1, 15);
    lightVP.lookAt(8 * light.normalized(), {0, 0, 0}, {0, 1, 0});

    const int resolution = frame.lesson == Floating ? 1024 : 128 << int(frame.value("quality"));
    if (!m_map.begin(resolution)) {
        fail(QStringLiteral("无法创建阴影贴图的深度缓冲。"));
        return;
    }

    // 第一轮。从灯的方向记录最近深度，GPU 直接把结果写进深度纹理。
    const float gap = frame.lesson == Floating ? frame.value("gap") : 0.65f;
    m_light.bind();
    m_light.setUniformValue("lightVP", lightVP);
    drawObjects(m_light, gap);
    m_light.release();
    m_map.finish(frame.size);

    if (frame.lesson == LightView && frame.enabled("preview")) {
        showDepth(frame);
        glBindTexture(GL_TEXTURE_2D, 0);
        return;
    }

    // 第二轮。相机独立于光源，每个可见位置还会再投影到灯的坐标系中。
    const QVector3D eye(3.6f, 4.1f, 6.2f);
    const float h = 2.55f / std::min(1.0f, frame.aspect);
    QMatrix4x4 cameraVP;
    cameraVP.ortho(-h * frame.aspect, h * frame.aspect, -h, h, 0.1f, 18.0f);
    cameraVP.lookAt(eye, {0, 0.42f, 0}, {0, 1, 0});

    m_camera.bind();
    m_camera.setUniformValue("cameraVP", cameraVP);
    m_camera.setUniformValue("lightVP", lightVP);
    m_camera.setUniformValue("light", light.normalized());
    m_camera.setUniformValue("eyeDirection", (eye - QVector3D(0, 0.42f, 0)).normalized());
    m_camera.setUniformValue("depthMap", 0);
    m_camera.setUniformValue("castShadows", frame.lesson != Floating || frame.enabled("shadow"));
    m_camera.setUniformValue("showMask", frame.enabled("mask"));
    m_camera.setUniformValue("radius", int(frame.value("radius")));
    const float bias = frame.lesson == Bias ? frame.value("bias") * 0.001f : 0.0025f;
    m_camera.setUniformValue("bias", bias);
    drawObjects(m_camera, gap);
    m_camera.release();
    glBindTexture(GL_TEXTURE_2D, 0);
}
