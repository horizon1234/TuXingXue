#include "TraceScene.h"

#include <QFile>
#include <QOpenGLVersionFunctionsFactory>

void TraceScene::initialize()
{
    if (!m_vao.create()) {
        fail(QStringLiteral("无法创建全屏三角形的 VAO"));
        return;
    }
    // 桌面 4.3 提供计算阶段。先判断真实版本，防止在旧驱动上调用空函数指针。
    if (!qEnvironmentVariableIntValue("LAB_COMPAT")
        && QOpenGLContext::currentContext()->format().version() >= qMakePair(4, 3))
        m_compute = QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_4_3_Core>();

    // GLSL 3.30 没有标准 #include。在 C++ 中按依赖顺序组合公共算法和入口。
    QByteArray source = m_compute ? "#version 430 core\n" : "#version 330 core\n";
    const QString entry = m_compute ? "Trace.comp" : "Compat.frag";
    const QStringList files = {"Intersect.glsl", "World.glsl", "Trace.glsl", entry};
    for (const auto &file : files) {
        QFile input(":/Chapter16/" + file);
        if (!input.open(QIODevice::ReadOnly)) {
            fail(input.fileName());
            return;
        }
        source += input.readAll() + "\n";
    }

    if (m_compute) {
        if (!m_kernel.addShaderFromSourceCode(QOpenGLShader::Compute, source) || !m_kernel.link()) {
            fail(entry + "\n" + m_kernel.log());
            return;
        }
        loadProgram(m_screen, ":/Chapter16/Screen.vert", ":/Chapter16/Display.frag");
    } else {
        if (!m_screen.addShaderFromSourceFile(QOpenGLShader::Vertex, ":/Chapter16/Screen.vert")
            || !m_screen.addShaderFromSourceCode(QOpenGLShader::Fragment, source) || !m_screen.link())
            fail(entry + "\n" + m_screen.log());
    }
}

void TraceScene::setParameters(QOpenGLShaderProgram &program, const Frame &frame, const QSize &size)
{
    // 像素矩形从 (0,0) 开始。两个入口通过相同尺寸与参数建立相机和世界。
    program.setUniformValue("extent", float(size.width()), float(size.height()));
    program.setUniformValue("lesson", frame.lesson);
    program.setUniformValue("debugView", int(frame.value("view")));
    program.setUniformValue("boxAngle", frame.lesson == 1 ? frame.value("angle") : 32.f);
    program.setUniformValue("ortho", frame.enabled("ortho"));
    program.setUniformValue("lampX", frame.lesson == 2 ? frame.value("lamp") : -3.0f);
    program.setUniformValue("shadows", frame.lesson != 2 || frame.enabled("shadows"));
    program.setUniformValue("shininess", frame.lesson == 2 ? frame.value("power") : 72.f);
    program.setUniformValue("maxDepth", int(frame.value("depth")));
    program.setUniformValue("mirror", frame.value("mirror"));
    program.setUniformValue("ior", frame.value("ior"));
    program.setUniformValue("absorption", frame.value("absorption"));
    program.setUniformValue("fresnel", frame.enabled("fresnel"));
}

void TraceScene::dispatch(const Frame &frame, const QSize &size)
{
    if (!m_image.isCreated() || m_image.width() != size.width() || m_image.height() != size.height()) {
        // 大小改变时才重新申请不可变存储。实验 1 用最近点放大每一个工作项。
        m_image.destroy();
        m_image.setSize(size.width(), size.height());
        m_image.setFormat(QOpenGLTexture::RGBA8_UNorm);
        m_image.setMipLevels(1);
        m_image.allocateStorage();
        m_image.setMinMagFilters(QOpenGLTexture::Nearest, QOpenGLTexture::Nearest);
    }
    m_kernel.bind();
    setParameters(m_kernel, frame, size);
    m_compute->glBindImageTexture(0, m_image.textureId(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);

    // 每组负责 8×8 个像素。向上取整覆盖右边和上边，着色器再排除越界调用。
    m_compute->glDispatchCompute((size.width() + 7) / 8, (size.height() + 7) / 8, 1);
    // 下一条绘制命令会采样这张纹理。屏障类型由下一步的读取方式决定。
    m_compute->glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);
    m_compute->glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    m_kernel.release();
}

void TraceScene::draw(const Frame &frame)
{
    const QSize size = frame.lesson == 0
        ? QSize(int(frame.value("columns")), int(frame.value("rows"))) : frame.size;
    glDisable(GL_DEPTH_TEST);
    QOpenGLVertexArrayObject::Binder vao(&m_vao);
    if (m_compute)
        dispatch(frame, size);

    m_screen.bind();
    if (m_compute) {
        m_image.bind(0);
        m_screen.setUniformValue("result", 0);
    } else {
        setParameters(m_screen, frame, size);
    }
    glDrawArrays(GL_TRIANGLES, 0, 3);
    if (m_compute)
        m_image.release(0);
    m_screen.release();
}
