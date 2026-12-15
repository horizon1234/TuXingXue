#pragma once

#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QSize>
#include <QVariantMap>

// 一帧只读数据。GUI 在同步阶段交出副本，渲染线程无需再访问 QML 对象。
struct Frame
{
    int chapter = 2;
    int lesson = 0;              // 章内编号从 0 开始，与 Lessons.js 的数组下标一致。
    float time = 0.0f;           // 播放秒数，暂停时保持不变。
    QSize size;                  // 离屏帧缓冲的物理像素尺寸。
    float aspect = 1.0f;
    QVariantMap parameters;

    float value(const char *key) const
    {
        return parameters.value(QString::fromLatin1(key)).toFloat();
    }

    bool enabled(const char *key) const { return value(key) != 0.0f; }
};

// 每章专注于自己的绘制步骤。公共渲染器负责上下文、清屏、状态复位和错误展示。
class Scene : protected QOpenGLFunctions_3_3_Core
{
public:
    virtual ~Scene() = default;
    virtual void initialize() = 0;
    virtual void draw(const Frame &frame) = 0;

    // 必须等 Qt 使当前 OpenGL 上下文生效之后，才能解析函数地址。
    void prepare();
    const QString &error() const { return m_error; }

protected:
    // 路径示例 ":/Chapter02/Point.vert"。加载失败后不再进入 draw()。
    bool loadProgram(QOpenGLShaderProgram &program, const char *vertex, const char *fragment);
    void fail(const QString &message) { m_error = message; }

private:
    QString m_error;
};
