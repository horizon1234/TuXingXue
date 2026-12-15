#include "DataScene.h"

#include "Models.h"

#include <algorithm>

void DataScene::initialize()
{
    // 一个场景可以使用不同顶点着色器。与其逐帧重建程序，不如切换已链接的程序。
    if (!loadProgram(m_attributes, ":/Chapter04/Attributes.vert", ":/Chapter04/Colors.frag") ||
        !loadProgram(m_instances, ":/Chapter04/Instances.vert", ":/Chapter04/Colors.frag"))
        return;

    m_cube.upload(Models::cube());
    m_pyramid.upload(Models::pyramid());
    m_orbit.upload(Models::orbit());
}

void DataScene::draw(const Frame &frame)
{
    // 实例化实验有独立的顶点着色器和投影。其余三项共享同一个属性布局。
    if (frame.lesson == 2) {
        instances(frame);
        return;
    }

    m_attributes.bind();
    if (frame.lesson == 3) {
        hierarchy(frame);
    } else {
        QMatrix4x4 projection, view;
        projection.perspective(40, frame.aspect, 0.1f, 30);
        view.translate(0, 0, -6);
        if (frame.lesson == 0)
            attributes(frame, projection * view);
        else
            visibility(frame, projection * view);
    }
    m_attributes.release();
}

void DataScene::drawMesh(Mesh &mesh, const QMatrix4x4 &mvp, const QVector3D &tint, int colorMode,
                         GLenum mode)
{
    // 三个 uniform 在本次绘制的所有顶点之间共享。调用 draw 前完成赋值。
    m_attributes.setUniformValue("mvp", mvp);
    m_attributes.setUniformValue("tint", tint);
    m_attributes.setUniformValue("colorMode", colorMode);
    mesh.draw(mode);
}

void DataScene::attributes(const Frame &frame, const QMatrix4x4 &camera)
{
    QMatrix4x4 model;
    model.rotate(22, 1, 0, 0);
    model.rotate(frame.value("yaw") + 25 * frame.time, 0, 1, 0);

    // 线框仍由同一批三角形产生。剔除背面后，正方形的分割对角线更易辨认。
    glEnable(GL_CULL_FACE);
    if (frame.enabled("wire"))
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    drawMesh(m_cube, camera * model, {0.25f, 0.87f, 0.85f}, int(frame.value("color")));
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_CULL_FACE);
}

void DataScene::visibility(const Frame &frame, const QMatrix4x4 &camera)
{
    if (!frame.enabled("depth"))
        glDisable(GL_DEPTH_TEST);

    // 背面剔除只受三角形的屏幕绕序影响，无法判断另一个物体是否挡住本物体。
    const int culling = int(frame.value("culling"));
    if (culling != 0) {
        glEnable(GL_CULL_FACE);
        glCullFace(culling == 1 ? GL_BACK : GL_FRONT);
    }

    // 两个立方体在空间中分离，投影区域却重叠。交换提交次序时保持变换不变。
    const auto drawCube = [&](bool front) {
        QMatrix4x4 model;
        model.translate(front ? -0.44f : 0.58f, front ? -0.2f : 0.23f, front ? 1.3f : -1.3f);
        model.rotate(18, 1, 0, 0);
        model.rotate(-29, 0, 1, 0);
        model.scale(front ? 0.65f : 0.98f);
        const QVector3D tint = front ? QVector3D(1, 0.63f, 0.22f) : QVector3D(0.24f, 0.88f, 0.90f);
        drawMesh(m_cube, camera * model, tint);
    };
    const bool farFirst = frame.enabled("farFirst");
    drawCube(!farFirst);
    drawCube(farFirst);

    glCullFace(GL_BACK);
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
}

void DataScene::instances(const Frame &frame)
{
    const int rows = int(frame.value("rows"));
    const int count = rows * 6;
    // 网格居中且始终完整落入正射视体。旋转只发生在每个单元内部。
    const float height = std::max(rows * 0.5f + 0.25f, 3.25f / frame.aspect);
    const float width = height * frame.aspect;
    QMatrix4x4 projection;
    projection.ortho(-width, width, -height, height, -2, 2);

    m_instances.bind();
    m_instances.setUniformValue("rows", rows);
    m_instances.setUniformValue("projection", projection);
    m_instances.setUniformValue("seconds", frame.time);

    if (frame.enabled("batch")) {
        // 一次 glDrawArraysInstanced，内置的实例号从 0 递增到 count − 1。
        m_instances.setUniformValue("first", 0);
        m_cube.draw(GL_TRIANGLES, count);
    } else {
        // 逐次提交时由 C++ 补上编号，着色器中的其余计算完全相同。
        for (int i = 0; i < count; ++i) {
            m_instances.setUniformValue("first", i);
            m_cube.draw();
        }
    }
    m_instances.release();
}
