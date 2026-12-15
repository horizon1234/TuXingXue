#include "CubeImages.h"

#include <QImage>
#include <QPainter>
#include <QVector3D>
#include <algorithm>
#include <cmath>

namespace {
constexpr int side = 256;

// 逆推 OpenGL 立方体贴图的寻址。s、t 已从 [0,1] 展开到 [-1,1]。
// 例如 +X 面满足 s = −z/x，t = −y/x，因此可以选方向 (1,−t,−s)。
QVector3D direction(int face, float s, float t)
{
    switch (face) {
    case 0: return {1, -t, -s};
    case 1: return {-1, -t, s};
    case 2: return {s, 1, t};
    case 3: return {s, -1, -t};
    case 4: return {s, -t, 1};
    default: return {-s, -t, -1};
    }
}

QImage labelFace(int face)
{
    const QColor colors[] = {"#de6953", "#a53c57", "#3dbf9a", "#147678", "#758bec", "#385cb0"};
    const QString names[] = {"+X", "-X", "+Y", "-Y", "+Z", "-Z"};
    QImage image(side, side, QImage::Format_RGBA8888);
    image.fill(colors[face]);
    QPainter painter(&image);
    painter.setPen(QColor(255, 255, 255, 56));
    for (int i = 0; i < side; i += 32) {
        painter.drawLine(0, i, side, i);
        painter.drawLine(i, 0, i, side);
    }

    // 透过天空盒的内侧看字。±X、±Z 面向左或右的变化与正视盒子外侧相反。
    QFont font;
    font.setPixelSize(50);
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(Qt::white);
    painter.drawText(image.rect(), Qt::AlignCenter, names[face]);
    painter.end();
    // 水平四面从内侧读字需左右翻转。正对 −Z 抬头、低头时，±Y 面的 +s 都朝右。
    return (face == 2 || face == 3) ? image : image.mirrored(true, false);
}

QVector3D landscape(QVector3D ray)
{
    // 以方向作为唯一自变量。每层山脊的角频率为整数，方位角首尾能对接。
    const float h = ray.y();
    const float azimuth = std::atan2(ray.x(), -ray.z());
    const QVector3D horizon(1.0f, 0.72f, 0.48f), zenith(0.08f, 0.27f, 0.62f);
    QVector3D color = horizon + (zenith - horizon) * std::sqrt(std::max(0.0f, h));

    const float sunDistance = (ray - QVector3D(0.32f, 0.31f, -0.89f).normalized()).length();
    color += QVector3D(0.5f, 0.39f, 0.12f) * std::exp(-6 * sunDistance);
    if (sunDistance < 0.083f)
        color = {1.0f, 0.99f, 0.82f};

    for (int layer = 0; layer < 3; ++layer) {
        float a = azimuth * (layer + 1) + 2.1f * layer;
        float ridge = 0.104f - 0.068f * layer + 0.064f * std::cos(6 * a)
                      + 0.029f * std::sin(14 * a) + 0.011f * std::sin(43 * a);
        if (h < ridge)
            color = QVector3D(0.63f, 0.49f, 0.56f) - layer * QVector3D(0.235f, 0.11f, 0.08f);
    }

    if (h < -0.13f) {
        // 湖面几道波纹增强反射球下半部的方向辨识度。
        float stripe = std::sin(130 * h + 5 * std::sin(azimuth * 17));
        color = QVector3D(0.04f, 0.41f, 0.55f) * (1.3f + h + 0.08f * stripe);
    }
    return color;
}

QImage mountainFace(int face)
{
    QImage image(side, side, QImage::Format_RGBA8888);
    for (int y = 0; y < side; ++y) {
        auto *pixel = image.scanLine(y);
        for (int x = 0; x < side; ++x) {
            // 直接按纹理首行的 t = 0 生成图像。已有方向变换，无须再次翻转。
            float s = 2.0f * (x + 0.5f) / side - 1;
            float t = 2.0f * (y + 0.5f) / side - 1;
            QVector3D rgb = landscape(direction(face, s, t).normalized());
            for (int k = 0; k < 3; ++k)
                *pixel++ = static_cast<uchar>(255 * std::clamp(rgb[k], 0.0f, 1.0f));
            *pixel++ = 255;
        }
    }
    return image;
}
} // namespace

bool CubeImages::upload(QOpenGLTexture &cube, bool labels)
{
    cube.setSize(side, side);
    cube.setFormat(QOpenGLTexture::RGBA8_UNorm);
    cube.setMipLevels(1);
    cube.allocateStorage();
    if (!cube.isStorageAllocated())
        return false;

    cube.setMinMagFilters(QOpenGLTexture::Linear, QOpenGLTexture::Linear);
    cube.setWrapMode(QOpenGLTexture::ClampToEdge);
    for (int i = 0; i < 6; ++i) {
        const auto face = QOpenGLTexture::CubeMapFace(QOpenGLTexture::CubeMapPositiveX + i);
        QImage image = labels ? labelFace(i) : mountainFace(i);
        cube.setData(0, 0, face, QOpenGLTexture::RGBA, QOpenGLTexture::UInt8, image.constBits());
    }
    return true;
}
