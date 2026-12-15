#include "TextureSampler.h"

#include <QImage>
#include <QOpenGLContext>
#include <algorithm>

namespace {
// 512×512 图像中的每个小格占 32×32 纹元，共 16×16 格。重复图案容易暴露混叠。
QImage checkerboard()
{
    QImage image(512, 512, QImage::Format_RGB32);
    const QRgb dark = qRgb(30, 73, 120);
    const QRgb light = qRgb(143, 236, 217);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x)
            image.setPixel(x, y, (x / 32 + y / 32) % 2 == 0 ? light : dark);
    }
    return image;
}
} // namespace

QString TextureSampler::initialize()
{
    initializeOpenGLFunctions();
    const QImage landscape(":/Chapter05/Alpine.png");
    if (!upload(m_landscape, landscape))
        return QStringLiteral("无法读取或上传 :/Chapter05/Alpine.png");
    if (!upload(m_checks, checkerboard()))
        return QStringLiteral("无法上传棋盘纹理。");

    // 在部分 OpenGL 3.3 驱动上，各向异性过滤属于可选扩展。
    const auto *gl = QOpenGLContext::currentContext();
    if (gl->hasExtension("GL_EXT_texture_filter_anisotropic")
        || gl->hasExtension("GL_ARB_texture_filter_anisotropic")) {
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &m_anisotropy);
    }
    return {};
}

bool TextureSampler::upload(QOpenGLTexture &texture, const QImage &source)
{
    if (source.isNull() || !texture.create())
        return false;

    // 让文件最下方一行对应 t = 0。显式转 RGBA，保证通道顺序与 GL_RGBA 匹配。
    const QImage rgba = source.convertToFormat(QImage::Format_RGBA8888).mirrored();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture.textureId());
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, rgba.width(), rgba.height(),
                 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.constBits());

    // 生成后续缩小层级。绘制时仍可只选第 0 级，切换过滤方式无需重新上传。
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    return true;
}

void TextureSampler::bind(bool checkerboard, int wrap, int filter)
{
    const auto &texture = checkerboard ? m_checks : m_landscape;
    glActiveTexture(GL_TEXTURE0);
    glBindSampler(0, 0); // 避免 Qt Quick 的独立采样器覆盖本次纹理参数。
    glBindTexture(GL_TEXTURE_2D, texture.textureId());

    // 两个轴使用同一种规则。只有 GL_CLAMP_TO_BORDER 会用到珊瑚色边框。
    const GLint wraps[] = {GL_REPEAT, GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_BORDER};
    const GLint mode = wraps[std::clamp(wrap, 0, 3)];
    const GLfloat border[] = {0.97f, 0.42f, 0.36f, 1.0f};
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, mode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, mode);
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    // 放大只能用最近点或线性。最后两项均在缩小时使用三线性，第 4 项还请求 AF。
    const GLint minFilters[] = {GL_NEAREST, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR,
                                GL_LINEAR_MIPMAP_LINEAR};
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilters[std::clamp(filter, 0, 3)]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter == 0 ? GL_NEAREST : GL_LINEAR);
    if (m_anisotropy > 1.0f)
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, filter == 3 ? m_anisotropy : 1.0f);
}
