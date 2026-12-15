#include "DetailScene.h"
#include "Relief.h"

#include "Chapter06/Geometry.h"
#include <QMatrix4x4>
#include <QtMath>
#include <algorithm>

void DetailScene::initialize()
{
    if (!loadProgram(m_program, ":/Chapter10/Detail.vert", ":/Chapter10/Detail.frag"))
        return;
    m_sphere.upload(makeSphere(96));

    // 手动上传原始四通道数据。法线和高度都按线性数值读取，不能执行 sRGB 转换。
    const auto image = Relief::surfaceMap();
    m_map.setFormat(QOpenGLTexture::RGBA8_UNorm);
    m_map.setSize(image.width(), image.height());
    m_map.setMipLevels(1);
    m_map.allocateStorage();
    m_map.setData(QOpenGLTexture::RGBA, QOpenGLTexture::UInt8, image.constBits());
    m_map.setWrapMode(QOpenGLTexture::Repeat);
    m_map.setMinMagFilters(QOpenGLTexture::Linear, QOpenGLTexture::Linear);
}

void DetailScene::draw(const Frame &frame)
{
    // 法线图只需一个四边形。置换时增加顶点数，避免采样不足导致山峰缺失。
    if (frame.lesson != Bump) {
        const int divisions = std::max(1, int(frame.value("segments")));
        if (m_segments != divisions) {
            m_panel.upload(Relief::grid(divisions));
            m_segments = divisions;
        }
    }

    QMatrix4x4 model;
    if (frame.lesson == HeightMap) {
        model.rotate(-frame.value("tilt"), 1, 0, 0);
        model.rotate(-18, 0, 0, 1);
    } else if (frame.lesson == NormalMap) {
        model.rotate(frame.value("yaw"), 0, 1, 0);
    }

    const float h = (frame.lesson == HeightMap ? 1.48f : 1.23f) / std::min(frame.aspect, 1.0f);
    QMatrix4x4 camera;
    camera.ortho(-h * frame.aspect, h * frame.aspect, -h, h, 0.1f, 12.0f);
    camera.lookAt({0, 0, 4}, {0, 0, 0}, {0, 1, 0});

    // 只移动灯，排除物体旋转带来的轮廓变化。
    const float angle = qDegreesToRadians(frame.value("angle")) + frame.time * 0.7f;
    const QVector3D light(std::sin(angle), std::cos(angle), 0.73f);
    glBindSampler(0, 0);
    m_map.bind(0);
    m_program.bind();
    m_program.setUniformValue("surfaceMap", 0);
    m_program.setUniformValue("mode", frame.lesson);
    m_program.setUniformValue("camera", camera);
    m_program.setUniformValue("model", model);
    m_program.setUniformValue("light", light.normalized());
    m_program.setUniformValue("amplitude", frame.value("amplitude"));
    m_program.setUniformValue("frequency", frame.value("frequency"));
    m_program.setUniformValue("preview", int(frame.value("preview")));
    m_program.setUniformValue("flipGreen", frame.enabled("flipGreen"));
    m_program.setUniformValue("edges", frame.enabled("edges"));
    m_program.setUniformValue("segments", float(m_segments));

    if (frame.lesson == Bump)
        m_sphere.draw();
    else
        m_panel.draw();
    m_program.release();
    m_map.release(0);
}
