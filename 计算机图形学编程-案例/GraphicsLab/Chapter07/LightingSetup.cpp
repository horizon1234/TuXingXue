#include "LightingSetup.h"

#include <QtMath>
#include <cmath>

namespace Lighting {

void setLight(QOpenGLShaderProgram &program, const Frame &frame, const QMatrix4x4 &view)
{
    // 固定仰角，沿水平方向移动灯。动画实验中，滑块给出摆动中心。
    float angle = frame.value("angle");
    if (frame.lesson == Shading)
        angle += 40.0f * std::sin(frame.time);
    const float radians = qDegreesToRadians(angle);
    const QVector3D direction(std::sin(radians), 0.55f, std::cos(radians));
    const float distance = frame.lesson == Sources ? frame.value("distance") : 3.0f;

    // 灯照向原点。方向用 mapVector 忽略相机平移，点用 map 保留平移。
    const QVector3D toLight = direction.normalized();
    program.setUniformValue("towardLamp", view.mapVector(toLight));
    program.setUniformValue("lampPosition", view.map(distance * toLight));

    // 其余实验固定使用无衰减的位置光，便于观察单独改变材质或算法的效果。
    const bool sources = frame.lesson == Sources;
    program.setUniformValue("lightKind", sources ? int(frame.value("kind")) : 1);
    program.setUniformValue("quadratic", sources ? 0.09f : 0.0f);
    program.setUniformValue("cutoffCos", std::cos(qDegreesToRadians(frame.value("cone"))));
}

void setMaterial(QOpenGLShaderProgram &program, const Frame &frame)
{
    struct Material {
        QVector3D ambient;
        QVector3D diffuse;
        QVector3D specular;
    };

    // 经验系数仅用于观察颜色与光泽，没有采用物理测量值。
    static const Material gold{{0.25f, 0.14f, 0.03f}, {0.78f, 0.49f, 0.10f}, {0.96f, 0.84f, 0.58f}};
    static const Material glaze{{0.03f, 0.18f, 0.22f}, {0.03f, 0.59f, 0.72f}, {0.90f, 0.98f, 1.00f}};
    static const Material silver{{0.19f, 0.21f, 0.24f}, {0.54f, 0.61f, 0.69f}, {0.93f, 0.96f, 1.00f}};
    static const Material presets[] = {gold, glaze, silver};

    Material selected = gold;
    if (frame.lesson == Sources || frame.lesson == Shading)
        selected = glaze;
    if (frame.lesson == Materials)
        selected = presets[qBound(0, int(frame.value("material")), 2)];
    if (frame.lesson == Texture) {
        // 中性的底色让纹理决定颜色。高光能单独保持白色，也能随纹理染色。
        selected = {{0.26f, 0.26f, 0.26f}, {0.78f, 0.78f, 0.78f}, {0.95f, 0.95f, 0.95f}};
    }

    // 滑块给出的指数必须大于零，前两个实验固定使用 36。
    const float shine = frame.lesson <= Sources ? 36.0f : frame.value("shine");
    program.setUniformValue("shininess", shine);
    program.setUniformValue("ka", selected.ambient);
    program.setUniformValue("kd", selected.diffuse);
    program.setUniformValue("ks", selected.specular);

    // 关闭某个分量等价于把对应的光强设为零。
    QVector3D weights(1, 1, 1);
    if (frame.lesson == Components)
        weights = {frame.value("ambient"), frame.value("diffuse"), frame.value("specular")};
    program.setUniformValue("weights", weights);
}

} // namespace Lighting
