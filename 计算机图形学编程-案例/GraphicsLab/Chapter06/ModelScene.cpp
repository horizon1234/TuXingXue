#include "ModelScene.h"
#include "Geometry.h"
#include "ObjReader.h"

#include <QMatrix4x4>
#include <algorithm>

namespace {
// 顺序和 Lessons.js 一致，便于对照每种模型自己的参数。
enum Lesson { Sphere, Torus, Crystal };
}

void ModelScene::initialize()
{
    if (!loadProgram(m_program, ":/Chapter06/Surface.vert", ":/Chapter06/Surface.frag"))
        return;

    // 资源内的模型来自独立文本文件，不需要用户额外配置运行目录。
    QString message;
    const MeshData crystal = readObj(":/Chapter06/Crystal.obj.txt", message);
    if (!message.isEmpty()) {
        fail(message);
        return;
    }
    m_crystal.upload(crystal);
}

void ModelScene::updateSurface(const Frame &frame)
{
    const int segments = std::clamp(int(frame.value("segments")), 4, 64);
    const float radius = std::clamp(frame.value("radius"), 0.08f, 0.50f);
    const bool indexed = frame.enabled("indexed");
    if (m_lesson == frame.lesson && m_segments == segments
        && m_radius == radius && m_indexed == indexed) {
        return;
    }

    MeshData grid = frame.lesson == Sphere ? makeSphere(segments) : makeTorus(segments, radius);
    if (indexed) {
        m_surface.upload(grid);
    } else {
        // 模仿程序 6.1，先在 CPU 端按索引顺序展开，GPU 只需顺序读 VBO。
        MeshData expanded;
        expanded.vertices.reserve(grid.indices.size());
        for (unsigned int index : grid.indices)
            expanded.vertices.push_back(grid.vertices[index]);
        m_surface.upload(expanded);
    }
    m_lesson = frame.lesson;
    m_segments = segments;
    m_radius = radius;
    m_indexed = indexed;
}

void ModelScene::drawWithEdges(Mesh &mesh, bool showEdges)
{
    // 第一次画实心面，启用深度偏移，让第二次绘制的同位置边线通过深度测试。
    m_program.setUniformValue("edgePass", false);
    if (showEdges) {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.0f, 1.0f);
    }
    mesh.draw();

    if (showEdges) {
        glDisable(GL_POLYGON_OFFSET_FILL);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        m_program.setUniformValue("edgePass", true);
        mesh.draw();
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

void ModelScene::draw(const Frame &frame)
{
    const bool imported = frame.lesson == Crystal;
    if (!imported)
        updateSurface(frame);

    // 主圆在 XZ 平面，倾斜后便能同时看到圆孔和管壁。窄窗口缩小模型，避免裁边。
    QMatrix4x4 projection;
    projection.perspective(42.0f, frame.aspect, 0.1f, 20.0f);
    QMatrix4x4 view;
    view.translate(0, 0, -4.3f);
    QMatrix4x4 model;
    model.rotate(frame.lesson == Torus ? 40.0f : 16.0f, 1, 0, 0);
    model.rotate(28.0f + frame.time * 21.0f, 0, 1, 0);
    model.scale(std::min(1.0f, frame.aspect) * (imported ? 1.0f : 1.12f));

    m_program.bind();
    m_program.setUniformValue("mvp", projection * view * model);
    m_program.setUniformValue("normalMatrix", model.normalMatrix());
    m_program.setUniformValue("separation", imported ? frame.value("gap") : 0.0f);
    // 环面沿主圆重复两次棋盘，随旋转可以看到图样经过闭合接缝。
    const int surfaceMode = frame.lesson == Torus ? 2 : int(frame.value("mode"));
    m_program.setUniformValue("mode", surfaceMode);
    drawWithEdges(imported ? m_crystal : m_surface, frame.enabled("edges"));
    m_program.release();
}
