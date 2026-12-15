#include "BezierScene.h"
#include "Sketch.h"

#include <QMatrix4x4>
#include <algorithm>

void BezierScene::initialize()
{
    loadProgram(m_program, ":/Chapter11/Sketch.vert", ":/Chapter11/Sketch.frag");
}

void BezierScene::draw(const Frame &frame)
{
    // 所有实验都由参数驱动，只有改变参数或窗口尺寸时才需要更新画面。
    const bool patch = frame.lesson == 3;
    const auto drawing = patch ? Sketch::surface(frame) : Sketch::curve(frame);
    m_triangles.upload(drawing.triangles);
    m_lines.upload(drawing.lines);
    m_dots.upload(drawing.dots);

    QMatrix4x4 transform;
    const float h = (patch ? 1.68f : 2.65f) / std::min(1.0f, frame.aspect);
    transform.ortho(-h * frame.aspect, h * frame.aspect, -h, h, -5, 5);
    if (patch) {
        transform.rotate(32, 1, 0, 0);
        transform.rotate(-34, 0, 1, 0);
    }

    m_program.bind();
    m_program.setUniformValue("transform", transform);
    m_program.setUniformValue("dotPass", false);
    m_program.setUniformValue("wire", false);

    if (patch) {
        // 实面略向后偏移，叠加的三角网与控制点不发生深度冲突。
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1, 1);
        m_triangles.draw();
        glDisable(GL_POLYGON_OFFSET_FILL);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        m_program.setUniformValue("wire", true);
        m_triangles.draw();
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        m_program.setUniformValue("wire", false);
    }

    // 辅助图形始终可见，控制网下沉到曲面下方时也能读出控制点位置。
    glDisable(GL_DEPTH_TEST);
    m_lines.draw(GL_LINES);
    if (!patch)
        m_triangles.draw();
    glEnable(GL_PROGRAM_POINT_SIZE);
    m_program.setUniformValue("dotPass", true);
    m_dots.draw(GL_POINTS);
    glDisable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_DEPTH_TEST);
    m_program.release();
}
