#include "TessellationScene.h"
#include "PatchGrid.h"

#include <QImage>
#include <QOpenGLContext>
#include <algorithm>
#include <cmath>

namespace {
enum Lesson { Levels, BezierPatch, Terrain, Adaptive };

QImage makeHeights()
{
    // 三个高斯峰叠加细小起伏。灰度在 CPU 合成一次，之后用相同纹理对照不同细分级别。
    QImage image(256, 256, QImage::Format_RGBA8888);
    const auto peak = [](float x, float y, float k) { return std::exp(-k * (x * x + y * y)); };
    for (int j = 0; j < image.height(); ++j) {
        for (int i = 0; i < image.width(); ++i) {
            const float x = i / 255.f, y = j / 255.f;
            float z = 0.90f * peak(x - 0.28f, y - 0.35f, 40)
                    + 0.75f * peak(x - 0.7f, y - 0.48f, 60)
                    + 0.45f * peak(x - 0.5f, y - 0.76f, 75);
            z += 0.06f * (1 + std::cos(36 * x) * std::sin(48 * y));
            const int gray = int(std::clamp(z, 0.0f, 1.0f) * 255);
            image.setPixel(i, j, qRgb(gray, gray, gray));
        }
    }
    return image;
}

PatchGrid settings(const Frame &frame)
{
    PatchGrid grid;
    grid.controls = Bezier::controlNet(3, frame.lesson == BezierPatch ? frame.value("height") : 0);
    grid.inner = std::clamp(int(frame.value("level")), 2, 64);
    grid.outer = frame.lesson == Levels ? int(frame.value("outer")) : grid.inner;
    grid.viewport = {float(frame.size.width()), float(frame.size.height())};
    if (frame.lesson == Adaptive) {
        grid.tiles = 4;
        grid.inner = grid.outer = 12;
        if (frame.enabled("adaptive"))
            grid.targetPixels = frame.value("pixels");
    }

    const float distance = frame.lesson == Adaptive ? frame.value("distance") : 4.0f;
    grid.mvp.perspective(45, frame.aspect, 0.1f, 20);
    grid.mvp.translate(0, -0.08f, -distance);
    grid.mvp.rotate(frame.lesson == Levels ? 60 : 31, 1, 0, 0);
    grid.mvp.rotate(-22, 0, 1, 0);
    grid.mvp.scale(std::min(1.0f, frame.aspect));
    return grid;
}
} // namespace

void TessellationScene::initialize()
{
    m_hardware = QOpenGLContext::currentContext()->format().majorVersion() >= 4
                 && qEnvironmentVariableIntValue("LAB_COMPAT") == 0;
    if (m_hardware) {
        // Qt 编译每个阶段，所有阶段就绪后再一起链接。
        if (!m_program.addShaderFromSourceFile(QOpenGLShader::TessellationControl, ":/Chapter12/Levels.tesc")
            || !m_program.addShaderFromSourceFile(QOpenGLShader::TessellationEvaluation, ":/Chapter12/Evaluate.tese")) {
            fail(QStringLiteral("曲面细分着色器编译失败\n") + m_program.log());
            return;
        }
    }
    const char *vertex = m_hardware ? ":/Chapter12/Control.vert" : ":/Chapter12/Compatible.vert";
    if (!loadProgram(m_program, vertex, ":/Chapter12/Relief.frag"))
        return;
    m_heightMap.setData(makeHeights(), QOpenGLTexture::DontGenerateMipMaps);
    m_heightMap.setWrapMode(QOpenGLTexture::ClampToEdge);
    m_heightMap.setMinMagFilters(QOpenGLTexture::Linear, QOpenGLTexture::Linear);
}

void TessellationScene::draw(const Frame &frame)
{
    const auto grid = settings(frame);
    m_program.bind();
    m_program.setUniformValue("mvp", grid.mvp);
    m_program.setUniformValue("terrain", frame.lesson >= Terrain);
    m_program.setUniformValue("heights", 0);
    const float amplitude = frame.lesson == Adaptive ? 0.72f : frame.value("height");
    m_program.setUniformValue("amplitude", frame.lesson >= Terrain ? amplitude : 0.f);
    glBindSampler(0, 0);
    m_heightMap.bind(0);

    if (m_hardware) {
        MeshData patch;
        for (const auto &point : grid.controls)
            patch.vertices.push_back({point});
        m_mesh.upload(patch);
        m_program.setPatchVertexCount(16);
        m_program.setUniformValue("tiles", grid.tiles);
        m_program.setUniformValue("innerLevel", float(grid.inner));
        m_program.setUniformValue("outerLevel", float(grid.outer));
        m_program.setUniformValue("viewport", grid.viewport);
        m_program.setUniformValue("targetPixels", grid.targetPixels);
    } else {
        m_mesh.upload(cpuTessellate(grid));
    }

    submit(grid.tiles * grid.tiles, frame.enabled("wire"));
    if (m_hardware)
        m_program.setPatchVertexCount(3);
    m_heightMap.release(0);
    m_program.release();
}

void TessellationScene::submit(int instances, bool edges)
{
    // 兼容网格已经在 CPU 上拼好全部补丁，不能再额外实例化。
    const auto drawMesh = [&] {
        if (m_hardware)
            m_mesh.draw(GL_PATCHES, instances);
        else
            m_mesh.draw();
    };
    m_program.setUniformValue("wire", false);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1, 1);
    drawMesh();
    glDisable(GL_POLYGON_OFFSET_FILL);
    if (edges) {
        m_program.setUniformValue("wire", true);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        drawMesh();
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}
