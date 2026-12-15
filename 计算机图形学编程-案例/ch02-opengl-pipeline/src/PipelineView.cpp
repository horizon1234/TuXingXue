#include "PipelineView.h"

#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QQuickOpenGLUtils>

#include <algorithm>

class PipelineRenderer : public QObject, public QQuickFramebufferObject::Renderer,
                         protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT

public:
    explicit PipelineRenderer(PipelineView *view)
    {
        connect(this, &PipelineRenderer::graphicsInfoReady,
                view, &PipelineView::setGraphicsInfo, Qt::QueuedConnection);
        connect(this, &PipelineRenderer::errorOccurred,
                view, &PipelineView::setErrorString, Qt::QueuedConnection);
    }

    void synchronize(QQuickFramebufferObject *item) override
    {
        // Qt blocks the GUI thread here. render() uses only the copied state.
        const auto *view = static_cast<const PipelineView *>(item);
        m_stage = view->stage();
        m_offset = view->offset();
    }

    void render() override
    {
        if (!m_initialized) {
            m_initialized = true;
            m_ready = initialize();
        }
        if (!m_ready) {
            QQuickOpenGLUtils::resetOpenGLState();
            return;
        }

        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

        if (m_stage == PipelineView::Clear) {
            // Program 2.1.
            glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
        } else {
            glClearColor(0.047f, 0.075f, 0.098f, 1.0f);
        }
        glClear(GL_COLOR_BUFFER_BIT);

        if (m_stage != PipelineView::Clear) {
            QOpenGLVertexArrayObject::Binder bindVao(&m_vao);
            if (m_stage == PipelineView::Point || m_stage == PipelineView::Fragment) {
                drawPoint();
            } else {
                drawTriangle();
            }
        }

        const GLenum error = glGetError();
        if (error != GL_NO_ERROR)
            emit errorOccurred(QStringLiteral("OpenGL error 0x%1").arg(error, 0, 16));
        QQuickOpenGLUtils::resetOpenGLState();
    }

signals:
    void graphicsInfoReady(const QString &info);
    void errorOccurred(const QString &error);

private:
    bool initialize()
    {
        if (!initializeOpenGLFunctions()) {
            emit errorOccurred(QStringLiteral("需要桌面 OpenGL 3.3 或更高版本。"));
            return false;
        }

        const auto version = reinterpret_cast<const char *>(glGetString(GL_VERSION));
        const auto renderer = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
        emit graphicsInfoReady(QStringLiteral("OpenGL %1  ·  %2")
                                  .arg(QString::fromLatin1(version), QString::fromLatin1(renderer)));

        // Core profile requires a VAO even when vertices come from gl_VertexID.
        if (!m_vao.create()) {
            emit errorOccurred(QStringLiteral("无法创建顶点数组对象（VAO）。"));
            return false;
        }

        return loadProgram(m_point, "point.vert", "solid.frag")
            && loadProgram(m_pattern, "point.vert", "pattern.frag")
            && loadProgram(m_triangle, "triangle.vert", "solid.frag");
    }

    bool loadProgram(QOpenGLShaderProgram &program, const char *vertex, const char *fragment)
    {
        // Programs 2.3 and 2.4. Shader filenames and logs help locate GLSL errors.
        const QString vertexPath = QStringLiteral(":/shaders/") + QLatin1String(vertex);
        const QString fragmentPath = QStringLiteral(":/shaders/") + QLatin1String(fragment);
        if (!program.addShaderFromSourceFile(QOpenGLShader::Vertex, vertexPath)) {
            emit errorOccurred(vertexPath + u'\n' + program.log());
            return false;
        }
        if (!program.addShaderFromSourceFile(QOpenGLShader::Fragment, fragmentPath)) {
            emit errorOccurred(fragmentPath + u'\n' + program.log());
            return false;
        }
        if (!program.link()) {
            emit errorOccurred(vertexPath + QStringLiteral(" + ") + fragmentPath
                               + u'\n' + program.log());
            return false;
        }
        return true;
    }

    void drawPoint()
    {
        const bool striped = m_stage == PipelineView::Fragment;
        QOpenGLShaderProgram &program = striped ? m_pattern : m_point;
        if (!program.bind()) {
            emit errorOccurred(program.log());
            return;
        }
        program.setUniformValue("pointSize", striped ? 96.0f : 30.0f);
        glEnable(GL_PROGRAM_POINT_SIZE);
        glDrawArrays(GL_POINTS, 0, 1);
        glDisable(GL_PROGRAM_POINT_SIZE);
        program.release();
    }

    void drawTriangle()
    {
        if (!m_triangle.bind()) {
            emit errorOccurred(m_triangle.log());
            return;
        }
        // Program 2.6. Keep the same shader and change the uniform each frame.
        m_triangle.setUniformValue("offset", m_stage == PipelineView::Animation ? m_offset : 0.0f);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        m_triangle.release();
    }

    int m_stage = PipelineView::Triangle;
    float m_offset = 0.0f;
    bool m_initialized = false;
    bool m_ready = false;
    QOpenGLVertexArrayObject m_vao;
    QOpenGLShaderProgram m_point;
    QOpenGLShaderProgram m_pattern;
    QOpenGLShaderProgram m_triangle;
};

PipelineView::PipelineView(QQuickItem *parent) : QQuickFramebufferObject(parent)
{
    // OpenGL's lower-left origin should appear below the center of the QML view.
    setMirrorVertically(true);
}

QQuickFramebufferObject::Renderer *PipelineView::createRenderer() const
{
    return new PipelineRenderer(const_cast<PipelineView *>(this));
}

void PipelineView::setStage(int stage)
{
    if (stage < Clear || stage > Animation || m_stage == stage)
        return;
    m_stage = stage;
    emit stageChanged();
    update();
}

void PipelineView::setOffset(float offset)
{
    offset = std::clamp(offset, -0.55f, 0.55f);
    if (m_offset == offset)
        return;
    m_offset = offset;
    emit offsetChanged();
    update();
}

void PipelineView::setGraphicsInfo(const QString &info)
{
    if (m_graphicsInfo == info)
        return;
    m_graphicsInfo = info;
    emit graphicsInfoChanged();
}

void PipelineView::setErrorString(const QString &error)
{
    if (m_errorString == error)
        return;
    m_errorString = error;
    emit errorStringChanged();
}

#include "PipelineView.moc"
