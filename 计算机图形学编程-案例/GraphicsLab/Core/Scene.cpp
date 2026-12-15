#include "Scene.h"

void Scene::prepare()
{
    if (!initializeOpenGLFunctions()) {
        fail(QStringLiteral("需要桌面 OpenGL 3.3 Core 或更新的驱动。"));
        return;
    }

    initialize();
}

// 对应教材程序 2.3 和 2.4。Qt 负责从资源读文件、编译和查询状态。
// 编译错误属于单个阶段，链接错误属于一对阶段的接口，因此分别报告。
bool Scene::loadProgram(QOpenGLShaderProgram &program, const char *vertex, const char *fragment)
{
    if (!program.addShaderFromSourceFile(QOpenGLShader::Vertex, vertex)) {
        fail(QString::fromLatin1(vertex) + u'\n' + program.log());
        return false;
    }
    if (!program.addShaderFromSourceFile(QOpenGLShader::Fragment, fragment)) {
        fail(QString::fromLatin1(fragment) + u'\n' + program.log());
        return false;
    }
    if (!program.link()) {
        fail(QStringLiteral("%1 + %2\n%3").arg(vertex, fragment, program.log()));
        return false;
    }
    return true;
}
