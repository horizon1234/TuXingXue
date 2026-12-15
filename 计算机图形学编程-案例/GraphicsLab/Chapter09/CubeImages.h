#pragma once

#include <QOpenGLTexture>

// 第一组纹理标出六个朝向，第二组用同样的面顺序绘制连续的山景。
namespace CubeImages {
bool upload(QOpenGLTexture &cube, bool labels);
}
