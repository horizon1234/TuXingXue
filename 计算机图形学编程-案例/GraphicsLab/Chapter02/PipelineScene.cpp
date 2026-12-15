#include "PipelineScene.h"

void PipelineScene::initialize()
{
    // Core 模式要求绘制时有一个 VAO，即使本章没有从缓冲区读取任何属性。
    if (!m_vao.create()) {
        fail(QStringLiteral("无法创建顶点数组对象。"));
        return;
    }
    if (!loadProgram(m_point, ":/Chapter02/Point.vert", ":/Chapter02/Solid.frag"))
        return;
    if (!loadProgram(m_stripes, ":/Chapter02/Point.vert", ":/Chapter02/Pattern.frag"))
        return;
    loadProgram(m_triangle, ":/Chapter02/Triangle.vert", ":/Chapter02/Solid.frag");
}

void PipelineScene::draw(const Frame &frame)
{
    if (frame.lesson == Clear) {
        // 程序 2.1。设置颜色不会改变现有画面，执行 glClear 才会填充缓冲区。
        glClearColor(frame.value("red"), frame.value("green"), frame.value("blue"), 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        return;
    }

    QOpenGLVertexArrayObject::Binder bind(&m_vao);
    glEnable(GL_PROGRAM_POINT_SIZE);
    if (frame.lesson == Point || frame.lesson == Stripes)
        drawPoint(frame);
    else
        drawTriangle(frame);
    glDisable(GL_PROGRAM_POINT_SIZE);
}

void PipelineScene::drawPoint(const Frame &frame)
{
    // 程序 2.2。两个程序共用位置和尺寸，只改变片段阶段的计算。
    const bool striped = frame.lesson == Stripes;
    auto &program = striped ? m_stripes : m_point;
    program.bind();
    program.setUniformValue("center", frame.value("x"), frame.value("y"));
    program.setUniformValue("pointSize", frame.value("side"));
    if (striped) {
        program.setUniformValue("width", frame.value("width"));
        program.setUniformValue("horizontal", frame.enabled("axis"));
    }
    glDrawArrays(GL_POINTS, 0, 1);
    program.release();
}

void PipelineScene::drawTriangle(const Frame &frame)
{
    // 程序 2.5、2.6。无需重新编译着色器，更新统一变量即可移动整个图元。
    m_triangle.bind();
    const bool moving = frame.lesson == Animation;
    m_triangle.setUniformValue("offset", moving ? frame.value("offset") : 0.0f);
    m_triangle.setUniformValue("scale", moving ? 1.0f : frame.value("scale"));
    m_triangle.setUniformValue("isosceles", frame.enabled("shape"));

    // 三次顶点调用完全相同。通过填充模式对照光栅化如何处理内部与边界。
    const int mode = int(frame.value("mode"));
    glPolygonMode(GL_FRONT_AND_BACK, mode == 1 ? GL_LINE : mode == 2 ? GL_POINT : GL_FILL);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    m_triangle.release();
}
