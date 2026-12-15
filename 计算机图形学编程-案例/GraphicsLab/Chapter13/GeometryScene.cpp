#include "GeometryScene.h"
#include "Chapter06/Geometry.h"

#include <QMatrix4x4>
#include <algorithm>

namespace {
enum Lesson { Move, Remove, Add, Convert };
}

bool GeometryScene::loadGeometry(QOpenGLShaderProgram &program, const char *file)
{
    // 在顶点、片段阶段之外增加几何阶段，最后一起检查接口并链接。
    if (!program.addShaderFromSourceFile(QOpenGLShader::Geometry, file)) {
        fail(QString::fromLatin1(file) + u'\n' + program.log());
        return false;
    }
    return loadProgram(program, ":/Chapter13/Torus.vert", ":/Chapter13/Light.frag");
}

void GeometryScene::initialize()
{
    if (!loadGeometry(m_faces, ":/Chapter13/Faces.geom"))
        return;
    loadGeometry(m_lines, ":/Chapter13/Lines.geom");
}

void GeometryScene::draw(const Frame &frame)
{
    // 调节位移和孔洞间隔只需改 uniform，只有基础网格密度变了才重新上传。
    const int count = std::clamp(int(frame.value("segments")), 6, 64);
    if (m_segments != count) {
        m_torus.upload(makeTorus(count));
        m_segments = count;
    }

    QMatrix4x4 modelView, projection;
    modelView.translate(0, 0, -4.45f);
    modelView.rotate(-12, 0, 0, 1);
    modelView.rotate(42, 1, 0, 0);
    modelView.rotate(frame.time * 22, 0, 1, 0);
    modelView.scale(std::min(frame.aspect, 1.0f));
    projection.perspective(40, frame.aspect, 0.1f, 12);

    // 在模型空间完成位移，再送往视觉空间着色，投影仅在发射顶点前执行。
    const auto begin = [&](QOpenGLShaderProgram &program) {
        program.bind();
        program.setUniformValue("modelView", modelView);
        program.setUniformValue("projection", projection);
        program.setUniformValue("amount", frame.value("amount"));
    };
    if (frame.lesson != Convert || frame.enabled("base")) {
        begin(m_faces);
        m_faces.setUniformValue("operation", frame.lesson);
        m_faces.setUniformValue("separate", frame.enabled("separate"));
        m_faces.setUniformValue("interval", std::max(2, int(frame.value("interval"))));
        if (frame.enabled("cull"))
            glEnable(GL_CULL_FACE);
        m_torus.draw();
        glDisable(GL_CULL_FACE);
        m_faces.release();
    }

    if (frame.lesson == Convert) {
        // 几何着色器一次只能指定一种输出图元。显示底面时要另画一轮。
        begin(m_lines);
        m_torus.draw();
        m_lines.release();
    }
}
