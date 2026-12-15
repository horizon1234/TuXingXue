#pragma once

#include <QQuickFramebufferObject>
#include <QString>

class PipelineView : public QQuickFramebufferObject
{
    Q_OBJECT
    Q_PROPERTY(int stage READ stage WRITE setStage NOTIFY stageChanged)
    Q_PROPERTY(float offset READ offset WRITE setOffset NOTIFY offsetChanged)
    Q_PROPERTY(QString graphicsInfo READ graphicsInfo NOTIFY graphicsInfoChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)

public:
    enum Stage {
        Clear, Point, Fragment, Triangle, Animation
    };
    Q_ENUM(Stage)

    explicit PipelineView(QQuickItem *parent = nullptr);
    Renderer *createRenderer() const override;

    int stage() const { return m_stage; }
    void setStage(int stage);
    float offset() const { return m_offset; }
    void setOffset(float offset);
    QString graphicsInfo() const { return m_graphicsInfo; }
    QString errorString() const { return m_errorString; }

signals:
    void stageChanged();
    void offsetChanged();
    void graphicsInfoChanged();
    void errorStringChanged();

private:
    friend class PipelineRenderer;
    void setGraphicsInfo(const QString &info);
    void setErrorString(const QString &error);

    int m_stage = Triangle;
    float m_offset = 0.0f;
    QString m_graphicsInfo;
    QString m_errorString;
};
