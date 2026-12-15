#pragma once

#include <QOpenGLFunctions_3_3_Core>
#include <QSize>

// 深度纹理有两种身份。第一轮是绘制目标，第二轮是供相机采样的图像。
class ShadowMap : protected QOpenGLFunctions_3_3_Core
{
public:
    ~ShadowMap();
    bool begin(int side);
    void finish(QSize canvas);

private:
    GLuint m_depth = 0;
    GLuint m_target = 0;
    GLint m_previous = 0;
    int m_side = 0;
};
