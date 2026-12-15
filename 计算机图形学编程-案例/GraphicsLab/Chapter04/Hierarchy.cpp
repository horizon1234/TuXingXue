#include "DataScene.h"

#include <QtMath>
#include <algorithm>
#include <cmath>
#include <stack>

// 只把层级中需要继承的变换留在栈上。用四棱锥和两个大小不同的立方体区分三代节点。
void DataScene::hierarchy(const Frame &frame)
{
    QMatrix4x4 projection, view;
    const float height = std::max(2.9f, 4.7f / frame.aspect);
    const float width = height * frame.aspect;
    projection.ortho(-width, width, -height, height, 0.1f, 30);
    view.lookAt({0, 7, 10}, {0, 0, 0}, {0, 1, 0});

    std::stack<QMatrix4x4> transforms;
    transforms.push(view);
    const auto drawRing = [&](float radius) {
        auto orbit = transforms.top();
        orbit.scale(radius);
        drawMesh(m_orbit, projection * orbit, {0.31f, 0.42f, 0.57f}, 1, GL_LINE_LOOP);
    };

    // 中心自转只影响四棱锥，弹出这一层后，行星的公转速度与中心自转无关。
    transforms.push(transforms.top());
    transforms.top().rotate(frame.time * 47, 0, 1, 0);
    transforms.top().scale(0.73f);
    drawMesh(m_pyramid, projection * transforms.top(), {1, 0.61f, 0.22f});
    transforms.pop();

    // 计算行星位置。这里只平移局部坐标系，子物体能够继承位移。
    constexpr float radius = 2.9f;
    drawRing(radius);
    const float phase = qDegreesToRadians(frame.value("phase") + 25 * frame.time);
    transforms.push(transforms.top());
    transforms.top().translate(radius * std::cos(phase), 0, radius * std::sin(phase));

    // 行星的自转与尺寸只属于自身。弹栈使卫星轨道不被旋转或压缩。
    transforms.push(transforms.top());
    transforms.top().rotate(frame.time * frame.value("spin"), 0, 1, 0);
    transforms.top().scale(0.46f);
    drawMesh(m_cube, projection * transforms.top(), {0.16f, 0.87f, 0.84f});
    transforms.pop();

    // 卫星也可临时改挂在根节点上。借此检验父级平移究竟影响了哪个物体。
    if (!frame.enabled("follow"))
        transforms.top() = view;
    constexpr float moonDistance = 1.4f;
    drawRing(moonDistance);
    transforms.top().rotate(125 * frame.time + 25, 0, 1, 0);
    transforms.top().translate(moonDistance, 0, 0);
    transforms.top().scale(0.20f);
    drawMesh(m_cube, projection * transforms.top(), {0.83f, 0.88f, 1});
    transforms.pop(); // 星体层
    transforms.pop(); // 视图层
}
