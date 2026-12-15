#include "LightingScene.h"

#include "Chapter06/Geometry.h"
#include "LightingSetup.h"

#include <QImage>
#include <QPainter>

namespace {

// 一块可平铺的瓷砖。边界上的半圆与相邻单元接续，变化的底色有助于观察高光染色。
QImage makeTile()
{
    QImage image(256, 256, QImage::Format_RGBA8888);
    image.fill(QColor("#195184"));
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor("#f5cc82"), 6));
    painter.setBrush(QColor("#109e9b"));
    for (int x : {0, 256}) {
        for (int y : {0, 256})
            painter.drawEllipse(QPoint(x, y), 92, 92);
    }
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QPoint(128, 128), 106, 106);
    painter.setBrush(QColor("#ff824b"));
    painter.drawEllipse(QPoint(128, 128), 22, 22);
    return image;
}

} // namespace

void LightingScene::initialize()
{
    // GLSL 允许同一阶段链接多个源文件。两种着色方式复用完全相同的 ADS 公式，
    // 在两个 main 函数中只需决定何时调用它。
    const QString lighting = QStringLiteral(":/Chapter07/Ads.glsl");
    if (!m_program.addShaderFromSourceFile(QOpenGLShader::Vertex, lighting)
        || !m_program.addShaderFromSourceFile(QOpenGLShader::Fragment, lighting)) {
        fail(lighting + u'\n' + m_program.log());
        return;
    }
    if (!loadProgram(m_program, ":/Chapter07/Lighting.vert", ":/Chapter07/Lighting.frag"))
        return;

    m_sphere.upload(makeSphere(96));
    m_torus.upload(makeTorus(96));
    m_coarseTorus.upload(makeTorus(16));

    // QImage 在 CPU 上画好一次，之后由 GPU 通过纹理单元 0 进行采样。
    m_pattern.setData(makeTile(), QOpenGLTexture::GenerateMipMaps);
    m_pattern.setWrapMode(QOpenGLTexture::Repeat);
    m_pattern.setMinificationFilter(QOpenGLTexture::LinearMipMapLinear);
    m_pattern.setMagnificationFilter(QOpenGLTexture::Linear);
}

void LightingScene::draw(const Frame &frame)
{
    using namespace Lighting;
    const bool ring = frame.lesson == Components || frame.lesson == Shading;
    const bool textured = frame.lesson == Texture;
    const int views = frame.lesson >= Materials ? 2 : 1;
    const int width = qMax(1, frame.size.width() / views);
    const int height = qMax(1, frame.size.height());

    QMatrix4x4 model;
    if (ring) {
        model.rotate(-18, 0, 0, 1);
        model.rotate(47, 1, 0, 0);   // 让原本水平放置的环面露出中心孔。
    } else if (textured) {
        model.rotate(frame.time * 16.0f, 0, 1, 0);
    }
    QMatrix4x4 view;
    view.lookAt({0, 0, 4}, {0, 0, 0}, {0, 1, 0});
    QMatrix4x4 projection;
    // 视锥较短一边的半宽固定，窄视口和宽视口都能完整容纳半径为 1 的球。
    const float x = 0.031f * width / qMin(width, height);
    const float y = 0.031f * height / qMin(width, height);
    projection.frustum(-x, x, -y, y, 0.1f, 20.0f);

    m_program.bind();
    m_program.setUniformValue("modelView", view * model);
    m_program.setUniformValue("normalMatrix", (view * model).normalMatrix());
    m_program.setUniformValue("projection", projection);
    setLight(m_program, frame, view);
    setMaterial(m_program, frame);

    m_program.setUniformValue("useTexture", textured);
    m_program.setUniformValue("tileCount", frame.value("tiles"));
    m_program.setUniformValue("tile", 0);
    if (textured)
        m_pattern.bind(0);

    Mesh &torus = frame.enabled("fine") || frame.lesson != Shading ? m_torus : m_coarseTorus;
    Mesh &mesh = ring ? torus : m_sphere;
    for (int panel = 0; panel < views; ++panel) {
        // 左右各用独立视口，只改变正在比较的那一个条件。
        const bool right = panel == 1;
        glViewport(panel * width, 0, width, height);
        m_program.setUniformValue("gouraud", frame.lesson == Shading && !right);
        m_program.setUniformValue("blinn", (frame.lesson == Materials && right) || textured);
        m_program.setUniformValue("exponentScale", frame.enabled("match") || textured ? 3.0f : 1.0f);
        m_program.setUniformValue("dyeHighlight", textured && right);
        mesh.draw();
    }

    if (textured)
        m_pattern.release(0);
    m_program.release();
    glViewport(0, 0, frame.size.width(), frame.size.height());
}
