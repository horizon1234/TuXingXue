#include "TextureScene.h"

#include <QMatrix4x4>
#include <algorithm>

namespace {
// 顺序和 Lessons.js 的四个实验保持一致。
enum Lesson { Mapping, Wrapping, Filtering, Perspective };

MeshData pyramid()
{
    // 依次走过底面的四个角。每个侧面都把顶点贴在图像的顶部中点。
    const QVector3D base[] = {{-0.88f, -0.72f, 0.88f}, {0.88f, -0.72f, 0.88f},
                              {0.88f, -0.72f, -0.88f}, {-0.88f, -0.72f, -0.88f}};
    const QVector3D apex(0, 1.15f, 0);
    MeshData mesh;
    for (int side = 0; side < 4; ++side) {
        const auto &left = base[side];
        const auto &right = base[(side + 1) % 4];
        const auto normal = QVector3D::normal(right - left, apex - left);
        mesh.vertices.push_back({left, normal, {0, 0}});
        mesh.vertices.push_back({right, normal, {1, 0}});
        mesh.vertices.push_back({apex, normal, {0.5f, 1}});
    }

    // 底面法线向下，两个三角形合起来正好覆盖整张图。
    const QVector3D down(0, -1, 0);
    const QVector2D uv[] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    for (int corner : {0, 2, 1, 0, 3, 2})
        mesh.vertices.push_back({base[corner], down, uv[corner]});
    return mesh;
}

MeshData board()
{
    // 共用对角线 0–2。倾斜平面时，未经透视校正的棋盘格会在这里弯折。
    const QVector3D front(0, 0, 1);
    return {{{{-1, -1, 0}, front, {0, 0}}, {{1, -1, 0}, front, {1, 0}},
             {{1, 1, 0}, front, {1, 1}}, {{-1, 1, 0}, front, {0, 1}}},
            {0, 1, 2, 0, 2, 3}};
}

QMatrix4x4 transform(const Frame &frame)
{
    QMatrix4x4 matrix;
    matrix.perspective(44.0f, frame.aspect, 0.1f, 20.0f);
    matrix.translate(0, 0, -4.2f);
    if (frame.lesson == Mapping) {
        matrix.rotate(frame.value("pitch"), 1, 0, 0);
        matrix.rotate(29.0f + 23.0f * frame.time, 0, 1, 0);
        matrix.scale(std::min(1.0f, frame.aspect));
    } else {
        // 负角绕 X 轴，令板顶远离眼睛。窄窗口下为近端预留左右空间。
        const float size = frame.lesson == Wrapping ? 1.45f : 1.52f;
        const float safeWidth = frame.lesson == Wrapping ? 1.45f : 1.01f;
        matrix.rotate(-frame.value("tilt"), 1, 0, 0);
        matrix.scale(std::min(size, safeWidth * frame.aspect), size, 1);
    }
    return matrix;
}
} // namespace

void TextureScene::initialize()
{
    if (!loadProgram(m_program, ":/Chapter05/Texture.vert", ":/Chapter05/Texture.frag"))
        return;

    const QString message = m_sampler.initialize();
    if (!message.isEmpty()) {
        fail(message);
        return;
    }
    m_pyramid.upload(pyramid());
    m_board.upload(board());
}

void TextureScene::draw(const Frame &frame)
{
    // 棋盘格用于观察过滤与透视，山景上下不对称，便于识别翻转和环绕。
    const bool checks = frame.lesson == Filtering || frame.lesson == Perspective || frame.enabled("checks");
    const int wrap = frame.lesson == Wrapping ? int(frame.value("wrap")) : 0;
    const int filter = frame.lesson == Filtering ? int(frame.value("filter")) : 2;
    m_sampler.bind(checks, wrap, filter);

    m_program.bind();
    m_program.setUniformValue("imageUnit", 0); // 采样器存纹理单元编号，不存纹理对象 ID。
    m_program.setUniformValue("mvp", transform(frame));
    m_program.setUniformValue("flipV", frame.enabled("flip"));
    m_program.setUniformValue("affine", frame.enabled("affine"));
    m_program.setUniformValue("repeatCount", frame.value("repeatCount"));
    m_program.setUniformValue("scroll", frame.lesson == Filtering ? frame.time * 0.04f : 0.0f);
    if (frame.lesson == Mapping)
        m_pyramid.draw();
    else
        m_board.draw();
    m_program.release();
    glBindTexture(GL_TEXTURE_2D, 0);
}
