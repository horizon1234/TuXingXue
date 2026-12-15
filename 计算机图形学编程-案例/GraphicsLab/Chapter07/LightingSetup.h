#pragma once

#include "Core/Scene.h"

#include <QMatrix4x4>

namespace Lighting {

// 顺序与 Lessons.js 一致。集中列出实验，避免在绘制流程中猜测数字的含义。
enum Lesson { Components, Sources, Materials, Shading, Texture };

// 光源位置先转到视觉空间，与着色器中的表面位置使用同一套坐标。
void setLight(QOpenGLShaderProgram &program, const Frame &frame, const QMatrix4x4 &view);

// 预设材质决定反射颜色。光泽度另由滑块控制，便于单独比较高光的宽度。
void setMaterial(QOpenGLShaderProgram &program, const Frame &frame);

} // namespace Lighting
