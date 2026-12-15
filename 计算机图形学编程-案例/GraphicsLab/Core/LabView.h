#pragma once

#include "Scene.h"

#include <QQuickFramebufferObject>

// 界面向 OpenGL 传递快照。每次发布都是一整组参数，换章时不会混用两章的数据。
class LabView : public QQuickFramebufferObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap frameState READ frameState WRITE setFrameState NOTIFY frameStateChanged)
    Q_PROPERTY(QString device READ device NOTIFY deviceChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit LabView(QQuickItem *parent = nullptr);
    Renderer *createRenderer() const override;

    QVariantMap frameState() const { return m_state; }
    void setFrameState(const QVariantMap &state);
    QString device() const { return m_device; }
    QString error() const { return m_error; }
    const Frame &frame() const { return m_frame; }

signals:
    void frameStateChanged();
    void deviceChanged();
    void errorChanged();

private:
    QVariantMap m_state;
    Frame m_frame;
    QString m_device;
    QString m_error;
};
