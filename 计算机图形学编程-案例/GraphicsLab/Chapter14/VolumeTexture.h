#pragma once

#include <QOpenGLTexture>

// 把随机数、棋盘格、横条纹放到一张体纹理的三个通道，14、15 章共用。
class VolumeTexture
{
public:
    bool create();
    void bind(int unit) { m_texture.bind(unit); }
    void release(int unit) { m_texture.release(unit); }

private:
    QOpenGLTexture m_texture{QOpenGLTexture::Target3D};
};
