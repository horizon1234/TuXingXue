#pragma once

#include "rasterizer.h"
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QStringList>

class RasterController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(QVariantList vertices READ vertices NOTIFY verticesChanged)
    Q_PROPERTY(int selectedVertex READ selectedVertex WRITE setSelectedVertex NOTIFY selectionChanged)
    Q_PROPERTY(int selectedX READ selectedX WRITE setSelectedX NOTIFY selectionChanged)
    Q_PROPERTY(int selectedY READ selectedY WRITE setSelectedY NOTIFY selectionChanged)
    Q_PROPERTY(double selectedIntensity READ selectedIntensity WRITE setSelectedIntensity NOTIFY selectionChanged)
    Q_PROPERTY(int totalSteps READ totalSteps NOTIFY planChanged)
    Q_PROPERTY(int visibleSteps READ visibleSteps WRITE setVisibleSteps NOTIFY frameChanged)
    Q_PROPERTY(int totalPixels READ totalPixels NOTIFY planChanged)
    Q_PROPERTY(int visiblePixels READ visiblePixels NOTIFY frameChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(int playbackInterval READ playbackInterval WRITE setPlaybackInterval NOTIFY playbackIntervalChanged)
    Q_PROPERTY(QString stepDescription READ stepDescription NOTIFY frameChanged)
    Q_PROPERTY(QString lesson READ lesson NOTIFY planChanged)
    Q_PROPERTY(QStringList presetNames READ presetNames NOTIFY modeChanged)
    Q_PROPERTY(bool degenerate READ degenerate NOTIFY planChanged)
public:
    explicit RasterController(QObject *parent = nullptr);
    int mode() const { return m_mode; }
    void setMode(int mode);
    QVariantList vertices() const;
    int selectedVertex() const { return m_selected; }
    void setSelectedVertex(int index);
    int selectedX() const { return m_vertices[m_selected].x; }
    int selectedY() const { return m_vertices[m_selected].y; }
    double selectedIntensity() const { return m_vertices[m_selected].intensity; }
    void setSelectedX(int x);
    void setSelectedY(int y);
    void setSelectedIntensity(double h);
    int totalSteps() const { return static_cast<int>(m_plan.steps.size()); }
    int visibleSteps() const { return m_visibleSteps; }
    void setVisibleSteps(int steps);
    int totalPixels() const { return m_plan.totalPixels; }
    int visiblePixels() const;
    bool playing() const { return m_playTimer.isActive(); }
    int playbackInterval() const { return m_playTimer.interval(); }
    void setPlaybackInterval(int ms);
    QString stepDescription() const;
    QString lesson() const;
    QStringList presetNames() const;
    bool degenerate() const { return m_plan.degenerate; }
    const QImage &image() const { return m_image; }
    const Rasterizer::Plan &plan() const { return m_plan; }
    const std::array<Rasterizer::Vertex, 3> &points() const { return m_vertices; }
    Q_INVOKABLE void moveVertex(int index, int x, int y);
    Q_INVOKABLE void setIntensity(int index, double intensity);
    Q_INVOKABLE void applyPreset(int index);
    Q_INVOKABLE void resetScene();
    Q_INVOKABLE void togglePlayback();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void rewind();
    Q_INVOKABLE void stepBack();
    Q_INVOKABLE void stepForward();
    Q_INVOKABLE void showAll();
signals:
    void modeChanged();
    void verticesChanged();
    void selectionChanged();
    void planChanged();
    void frameChanged();
    void playingChanged();
    void playbackIntervalChanged();
private:
    void rebuild(bool forceComplete = false);
    void publishFrame();
    std::array<Rasterizer::Vertex, 3> m_vertices;
    Rasterizer::Plan m_plan;
    QImage m_image;
    QTimer m_playTimer;
    int m_mode = 0;
    int m_selected = 0;
    int m_visibleSteps = 0;
};
