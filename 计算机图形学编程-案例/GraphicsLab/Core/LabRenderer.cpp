#include "LabRenderer.h"
#include "LabView.h"
#include "Chapter02/PipelineScene.h"
#include "Chapter03/MathScene.h"
#include "Chapter04/DataScene.h"
#include "Chapter05/TextureScene.h"
#include "Chapter06/ModelScene.h"
#include "Chapter07/LightingScene.h"
#include "Chapter08/ShadowScene.h"
#include "Chapter09/SkyScene.h"
#include "Chapter10/DetailScene.h"
#include "Chapter11/BezierScene.h"
#include "Chapter12/TessellationScene.h"
#include "Chapter13/GeometryScene.h"
#include "Chapter14/EffectsScene.h"
#include "Chapter15/WaterScene.h"
#include "Chapter16/TraceScene.h"

#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QQuickOpenGLUtils>

// 惰性创建当前章，避免在进入目录时就分配全部纹理、网格和着色器。
static std::unique_ptr<Scene> makeScene(int chapter)
{
    switch (chapter) {
    case 2: return std::make_unique<PipelineScene>();
    case 3: return std::make_unique<MathScene>();
    case 4: return std::make_unique<DataScene>();
    case 5: return std::make_unique<TextureScene>();
    case 6: return std::make_unique<ModelScene>();
    case 7: return std::make_unique<LightingScene>();
    case 8: return std::make_unique<ShadowScene>();
    case 9: return std::make_unique<SkyScene>();
    case 10: return std::make_unique<DetailScene>();
    case 11: return std::make_unique<BezierScene>();
    case 12: return std::make_unique<TessellationScene>();
    case 13: return std::make_unique<GeometryScene>();
    case 14: return std::make_unique<EffectsScene>();
    case 15: return std::make_unique<WaterScene>();
    case 16: return std::make_unique<TraceScene>();
    default: return nullptr;
    }
}

QOpenGLFramebufferObject *LabRenderer::createFramebufferObject(const QSize &size)
{
    // 离屏帧缓冲也需要深度附件，否则立方体各面的遮挡将取决于绘制顺序。
    QOpenGLFramebufferObjectFormat format;
    format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
    return new QOpenGLFramebufferObject(size, format);
}

void LabRenderer::synchronize(QQuickFramebufferObject *item)
{
    // 只有这个回调执行期间，Qt 保证 GUI 线程不会修改界面数据。
    m_frame = static_cast<LabView *>(item)->frame();
}

void LabRenderer::beginFrame()
{
    m_frame.size = framebufferObject()->size();
    m_frame.aspect = float(m_frame.size.width()) / m_frame.size.height();
    glViewport(0, 0, m_frame.size.width(), m_frame.size.height());

    // 上一节可能画了线框、禁用了深度测试或改变了绕序。每帧从同一组状态出发。
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_CLIP_DISTANCE0);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glActiveTexture(GL_TEXTURE0);
    glBindSampler(0, 0);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glClearDepth(1.0);
    glClearColor(16 / 255.f, 28 / 255.f, 48 / 255.f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void LabRenderer::render()
{
    if (m_loadedChapter == -1) {
        if (!initializeOpenGLFunctions()) {
            showError(QStringLiteral("未能初始化桌面 OpenGL 3.3 Core，请检查显卡驱动。"));
            return;
        }
    }

    beginFrame();
    if (m_loadedChapter != m_frame.chapter) {
        m_scene = makeScene(m_frame.chapter);
        m_loadedChapter = m_frame.chapter;
        if (m_scene)
            m_scene->prepare();
        reportDevice();
    }

    if (m_scene && m_scene->error().isEmpty())
        m_scene->draw(m_frame);

    QString error = m_scene ? m_scene->error() : QStringLiteral("章节未注册");
    for (GLenum code = glGetError(); code != GL_NO_ERROR; code = glGetError())
        error += QStringLiteral("\nOpenGL 错误 0x%1").arg(code, 0, 16);
    showError(error);

    // 与 QML 共用上下文。线框尤其容易污染界面的文字和矩形，需手动复原。
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glFrontFace(GL_CCW);
    glDisable(GL_PROGRAM_POINT_SIZE);
    QQuickOpenGLUtils::resetOpenGLState();
}

void LabRenderer::showError(const QString &message)
{
    if (m_error == message)
        return;
    m_error = message;
    emit reportError(message);
}

void LabRenderer::reportDevice()
{
    // 标明实际执行阶段，避免把兼容模式的模拟结果误认成硬件执行过程。
    const auto version = QOpenGLContext::currentContext()->format().version();
    const bool compat = qEnvironmentVariableIntValue("LAB_COMPAT") != 0;
    QString path;
    if (m_loadedChapter == 12)
        path = !compat && version.first >= 4 ? "GPU 曲面细分" : "CPU 网格近似";
    else if (m_loadedChapter == 16)
        path = !compat && version >= qMakePair(4, 3) ? "计算着色器" : "片段着色器兼容";

    const auto *device = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
    const auto api = QStringLiteral("OpenGL %1.%2").arg(version.first).arg(version.second);
    emit deviceReady((path.isEmpty() ? api : api + "   ·   " + path) + "   ·   " + device);
}
