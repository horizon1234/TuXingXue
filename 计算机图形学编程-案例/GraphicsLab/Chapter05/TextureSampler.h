#pragma once

#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLTexture>

// 第 5 章只使用纹理单元 0。纹理对象由 Qt 释放，上传和采样参数保留原生 GL 调用。
class TextureSampler : protected QOpenGLFunctions_3_3_Core
{
public:
    QString initialize();
    void bind(bool checkerboard, int wrap, int filter);

private:
    bool upload(QOpenGLTexture &texture, const QImage &source);
    QOpenGLTexture m_landscape{QOpenGLTexture::Target2D};
    QOpenGLTexture m_checks{QOpenGLTexture::Target2D};
    GLfloat m_anisotropy = 1.0f;
};
