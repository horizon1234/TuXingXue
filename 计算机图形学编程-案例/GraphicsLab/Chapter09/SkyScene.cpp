#include "SkyScene.h"
#include "CubeImages.h"

#include "Chapter04/Models.h"
#include "Chapter06/Geometry.h"
#include <QMatrix4x4>
#include <QtMath>
#include <algorithm>

void SkyScene::initialize()
{
    if (!loadProgram(m_sky, ":/Chapter09/Sky.vert", ":/Chapter09/Sky.frag")
        || !loadProgram(m_object, ":/Chapter09/Mirror.vert", ":/Chapter09/Mirror.frag"))
        return;
    if (!CubeImages::upload(m_labels, true) || !CubeImages::upload(m_sunset, false)) {
        fail(QStringLiteral("六面纹理存储分配失败。"));
        return;
    }
    m_cube.upload(Models::cube());
    m_ring.upload(makeTorus(96));
    m_sphere.upload(makeSphere(96));
}

void SkyScene::draw(const Frame &frame)
{
    // 默认朝 −Z。第一课自由转头，第二课固定朝向横移，第三课绕物体转动。
    const bool orbit = frame.lesson == Reflection;
    const float yaw = qDegreesToRadians(frame.value("yaw"));
    const float pitch = qDegreesToRadians(frame.value("pitch"));
    QVector3D look(std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch));
    const QVector3D eye = orbit ? -3.6f * look : QVector3D(frame.value("travel"), 0, 3.6f);
    QMatrix4x4 view;
    view.lookAt(eye, eye + look, {0, 1, 0});
    QMatrix4x4 projection;
    const float halfHeight = frame.lesson == Faces ? 0.09f
                                                   : 0.045f / std::min(1.0f, frame.aspect);
    const float halfWidth = halfHeight * frame.aspect;
    projection.frustum(-halfWidth, halfWidth, -halfHeight, halfHeight, 0.1f, 30);

    auto &cube = frame.enabled("labels") ? m_labels : m_sunset;
    glActiveTexture(GL_TEXTURE0);
    glBindSampler(0, 0);
    cube.bind(0);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    // 从盒内到六面取样，先画最远背景。错误示范把横向位移也传给小盒子。
    glDisable(GL_DEPTH_TEST);
    m_sky.bind();
    m_sky.setUniformValue("environment", 0);
    m_sky.setUniformValue("projection", projection);
    m_sky.setUniformValue("view", view);
    m_sky.setUniformValue("drift", frame.enabled("drift") ? frame.value("travel") : 0.0f);
    m_cube.draw();
    m_sky.release();
    glEnable(GL_DEPTH_TEST);

    if (frame.lesson != Faces) {
        QMatrix4x4 model;
        model.rotate(-18.0f, 0, 0, 1);
        model.rotate(50.0f + 16 * std::sin(frame.time), 1, 0, 0);
        m_object.bind();
        m_object.setUniformValue("environment", 0);
        m_object.setUniformValue("cameraVP", projection * view);
        m_object.setUniformValue("model", model);
        m_object.setUniformValue("eye", eye);
        m_object.setUniformValue("polish", frame.value("polish"));
        if (orbit && !frame.enabled("ring"))
            m_sphere.draw();
        else
            m_ring.draw();
        m_object.release();
    }

    cube.release(0);
    glDisable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
}
