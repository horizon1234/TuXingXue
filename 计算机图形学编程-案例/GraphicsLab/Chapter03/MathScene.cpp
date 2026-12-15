#include "MathScene.h"
#include "Diagram.h"

#include <QtMath>
#include <algorithm>
#include <cmath>

namespace {
const QVector3D teal{0.25f, 0.89f, 0.84f};
const QVector3D amber{1.0f, 0.66f, 0.25f};
const QVector3D white{1, 1, 1};
} // namespace

void MathScene::initialize()
{
    if (!loadProgram(m_program, ":/Chapter03/Transform.vert", ":/Chapter03/Diagram.frag"))
        return;

    m_grid.upload(Diagram::grid());
    m_circle.upload(Diagram::circle());
    m_arrow.upload(Diagram::arrow());
    m_bar.upload(Diagram::bar());
    m_house.upload(Diagram::house());
}

void MathScene::render(Mesh &mesh, const QMatrix4x4 &transform, const QVector3D &tint, GLenum mode)
{
    m_program.setUniformValue("transform", transform);
    m_program.setUniformValue("tint", tint);
    mesh.draw(mode);
}

void MathScene::draw(const Frame &frame)
{
    m_program.bind();
    if (frame.lesson < 2) {
        // 图纸上的对象都位于 z = 0，后画的图形应覆盖先画的网格。
        glDisable(GL_DEPTH_TEST);
        const float radius = frame.lesson == 0 ? 3.6f : 2.8f;
        const float height = radius / std::min(frame.aspect, 1.0f);
        const float width = height * frame.aspect;
        QMatrix4x4 projection;
        projection.ortho(-width, width, -height, height, -1, 1);
        render(m_grid, projection, white, GL_LINES);

        if (frame.lesson == 0)
            transforms(frame, projection);
        else
            vectors(frame, projection);
    } else {
        camera(frame);
    }
    m_program.release();
}

void MathScene::transforms(const Frame &frame, const QMatrix4x4 &projection)
{
    // 分开构造 T、R、S，再按数学表达式相乘。Qt 的 rotate 参数是角度。
    QMatrix4x4 translation, rotation, scale;
    translation.translate(frame.value("distance"), 0, 0);
    rotation.rotate(frame.value("angle"), 0, 0, 1);
    scale.scale(frame.value("size"));

    const auto spin = translation * rotation * scale;
    const auto orbit = rotation * translation * scale;
    const bool translateFirst = frame.enabled("order");

    // 箭尖轨迹显出旋转中心。先转再移，以平移后的点为圆心；先移再转，以原点为圆心。
    QMatrix4x4 orbitPath;
    orbitPath.scale(frame.value("distance") + frame.value("size"));
    const auto spinPath = translation * scale;
    render(m_circle, projection * spinPath, 0.68f * (translateFirst ? teal : amber), GL_LINES);
    render(m_circle, projection * orbitPath, 0.68f * (translateFirst ? amber : teal), GL_LINES);

    // 灰色为原图。对照组和实验组可以重合，最后绘制当前选中的橙色箭头。
    render(m_arrow, projection, {0.39f, 0.47f, 0.58f});
    render(m_arrow, projection * (translateFirst ? spin : orbit), teal);
    render(m_arrow, projection * (translateFirst ? orbit : spin), amber);
}

void MathScene::vectors(const Frame &frame, const QMatrix4x4 &projection)
{
    const float angle = frame.value("angle");
    const QVector3D a{1, 0, 0};
    const float radians = qDegreesToRadians(angle);
    const QVector3D b{std::cos(radians), std::sin(radians), 0};
    const float dot = QVector3D::dotProduct(a, b);
    const float crossZ = QVector3D::crossProduct(a, b).z();

    // 单位向量放大两格。A 沿 +X，B 在 A 方向的有符号分量恰好是 A·B。
    QMatrix4x4 basis = projection;
    basis.scale(2, 2, 1);
    render(m_circle, basis, {0.31f, 0.46f, 0.60f}, GL_LINES);
    render(m_arrow, basis, teal);
    QMatrix4x4 rotated = basis;
    rotated.rotate(angle, 0, 0, 1);
    render(m_arrow, rotated, amber);

    // B 在 y 轴的分量恰好是 (A×B).z。叉积本身垂直于画面，白线只标分量。
    if (frame.enabled("guides")) {
        QMatrix4x4 horizontal = basis;
        horizontal.scale(dot, 0.026f, 1);
        render(m_bar, horizontal, white);
        QMatrix4x4 vertical = basis;
        vertical.translate(dot, 0, 0);
        vertical.rotate(90, 0, 0, 1);
        vertical.scale(crossZ, 0.018f, 1);
        render(m_bar, vertical, white);
    }
}

void MathScene::camera(const Frame &frame)
{
    QMatrix4x4 projection, view;
    const bool orbit = frame.lesson == 3;
    const float separation = orbit ? 3.0f : frame.value("gap");
    // 正射窗口与透视视锥在近房正面（距眼 6）处等宽，便于单变量对照。
    const float height = 2.65f / std::min(1.0f, frame.aspect);
    const float width = height * frame.aspect;
    if (orbit) {
        const float angle = qDegreesToRadians(frame.value("yaw"));
        const QVector3D target{0, 1, -2};
        const QVector3D offset{8.5f * std::sin(angle), frame.value("rise"), 8.5f * std::cos(angle)};
        view.lookAt(target + offset, target, {0, 1, 0});
        projection.perspective(frame.value("fov"), frame.aspect, 0.1f, 40);
    } else {
        view.lookAt({0, 1, 6}, {0, 1, 0}, {0, 1, 0});
        if (frame.enabled("ortho"))
            projection.ortho(-width, width, -height, height, 0.1f, 40);
        else {
            // 按相似三角形把近墙处的窗口缩放至距离为 0.1 的近裁剪面。
            constexpr float ratio = 0.1f / 6;
            projection.frustum(-width * ratio, width * ratio, -height * ratio, height * ratio, 0.1f, 40);
        }
    }

    // xy 网格旋转成 xz 地板。两栋房子复用模型，只改平移与色调。
    const QMatrix4x4 camera = projection * view;
    auto floor = camera;
    floor.rotate(-90, 1, 0, 0);
    render(m_grid, floor, white, GL_LINES);
    auto nearHouse = camera;
    nearHouse.translate(-1.35f, 0, 0);
    render(m_house, nearHouse, amber);
    auto farHouse = camera;
    farHouse.translate(1.35f, 0, -separation);
    render(m_house, farHouse, teal);
}
