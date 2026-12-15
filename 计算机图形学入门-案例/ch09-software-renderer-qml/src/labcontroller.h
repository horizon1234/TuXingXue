#pragma once
#include "softwarerenderer.h"
#include <QObject>
#include <QQuickImageProvider>
#include <QMutex>
#include <QTimer>
#include <QStringList>

class FrameProvider : public QQuickImageProvider {
public:
    FrameProvider();
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
    void publish(const QImage &frame, const QImage &diagnostic);
private:
    QImage m_frame, m_diagnostic;
    QMutex m_mutex;
};

class LabController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool extended READ extended CONSTANT)
    Q_PROPERTY(QStringList stageNames READ stageNames CONSTANT)
    Q_PROPERTY(int stage READ stage WRITE setStage NOTIFY stateChanged)
    Q_PROPERTY(int preset READ preset WRITE setPreset NOTIFY stateChanged)
    Q_PROPERTY(float angle READ angle WRITE setAngle NOTIFY stateChanged)
    Q_PROPERTY(float modelX READ modelX WRITE setModelX NOTIFY stateChanged)
    Q_PROPERTY(float modelZ READ modelZ WRITE setModelZ NOTIFY stateChanged)
    Q_PROPERTY(float modelScale READ modelScale WRITE setModelScale NOTIFY stateChanged)
    Q_PROPERTY(float yaw READ yaw WRITE setYaw NOTIFY stateChanged)
    Q_PROPERTY(float elevation READ elevation WRITE setElevation NOTIFY stateChanged)
    Q_PROPERTY(float distance READ distance WRITE setDistance NOTIFY stateChanged)
    Q_PROPERTY(float projection READ projection WRITE setProjection NOTIFY stateChanged)
    Q_PROPERTY(float nearPlane READ nearPlane WRITE setNearPlane NOTIFY stateChanged)
    Q_PROPERTY(bool clipping READ clipping WRITE setClipping NOTIFY stateChanged)
    Q_PROPERTY(bool depthTest READ depthTest WRITE setDepthTest NOTIFY stateChanged)
    Q_PROPERTY(bool culling READ culling WRITE setCulling NOTIFY stateChanged)
    Q_PROPERTY(bool reverseOrder READ reverseOrder WRITE setReverseOrder NOTIFY stateChanged)
    Q_PROPERTY(int shading READ shading WRITE setShading NOTIFY stateChanged)
    Q_PROPERTY(int filter READ filter WRITE setFilter NOTIFY stateChanged)
    Q_PROPERTY(bool perspectiveCorrect READ perspectiveCorrect WRITE setPerspectiveCorrect NOTIFY stateChanged)
    Q_PROPERTY(bool orthographic READ orthographic WRITE setOrthographic NOTIFY stateChanged)
    Q_PROPERTY(float orthoSize READ orthoSize WRITE setOrthoSize NOTIFY stateChanged)
    Q_PROPERTY(float lightX READ lightX WRITE setLightX NOTIFY stateChanged)
    Q_PROPERTY(float lightY READ lightY WRITE setLightY NOTIFY stateChanged)
    Q_PROPERTY(float strength READ strength WRITE setStrength NOTIFY stateChanged)
    Q_PROPERTY(float bias READ bias WRITE setBias NOTIFY stateChanged)
    Q_PROPERTY(bool effectEnabled READ effectEnabled WRITE setEffectEnabled NOTIFY stateChanged)
    Q_PROPERTY(bool pcf READ pcf WRITE setPcf NOTIFY stateChanged)
    Q_PROPERTY(int resolution READ resolution WRITE setResolution NOTIFY stateChanged)
    Q_PROPERTY(bool animating READ animating WRITE setAnimating NOTIFY stateChanged)
    Q_PROPERTY(int revision READ revision NOTIFY frameChanged)
    Q_PROPERTY(double milliseconds READ milliseconds NOTIFY frameChanged)
    Q_PROPERTY(QString summary READ summary NOTIFY frameChanged)
    Q_PROPERTY(QString lesson READ lesson NOTIFY stateChanged)
    Q_PROPERTY(QString pipeline READ pipeline NOTIFY stateChanged)
    Q_PROPERTY(QString diagnosticTitle READ diagnosticTitle NOTIFY stateChanged)
    Q_PROPERTY(QString matrixText READ matrixText NOTIFY frameChanged)
    Q_PROPERTY(QString pixelText READ pixelText NOTIFY pixelChanged)
public:
    explicit LabController(FrameProvider *provider, QObject *parent = nullptr);
    bool extended() const;
    QStringList stageNames() const;
    int stage() const { return m_stage; } void setStage(int);
    int preset() const { return m_preset; } void setPreset(int);
    float angle() const { return m_angle; } void setAngle(float);
    float modelX() const { return m_modelX; } void setModelX(float);
    float modelZ() const { return m_modelZ; } void setModelZ(float);
    float modelScale() const { return m_modelScale; } void setModelScale(float);
    float yaw() const { return m_yaw; } void setYaw(float);
    float elevation() const { return m_elevation; } void setElevation(float);
    float distance() const { return m_distance; } void setDistance(float);
    float projection() const { return m_projection; } void setProjection(float);
    float nearPlane() const { return m_near; } void setNearPlane(float);
    bool clipping() const { return m_clipping; } void setClipping(bool);
    bool depthTest() const { return m_depth; } void setDepthTest(bool);
    bool culling() const { return m_culling; } void setCulling(bool);
    bool reverseOrder() const { return m_reverse; } void setReverseOrder(bool);
    int shading() const { return m_shading; } void setShading(int);
    int filter() const { return m_filter; } void setFilter(int);
    bool perspectiveCorrect() const { return m_perspective; } void setPerspectiveCorrect(bool);
    bool orthographic() const { return m_orthographic; } void setOrthographic(bool);
    float orthoSize() const { return m_orthoSize; } void setOrthoSize(float);
    float lightX() const { return m_lightX; } void setLightX(float);
    float lightY() const { return m_lightY; } void setLightY(float);
    float strength() const { return m_strength; } void setStrength(float);
    float bias() const { return m_bias; } void setBias(float);
    bool effectEnabled() const { return m_effect; } void setEffectEnabled(bool);
    bool pcf() const { return m_pcf; } void setPcf(bool);
    int resolution() const { return m_resolution; } void setResolution(int);
    bool animating() const { return m_animation.isActive(); } void setAnimating(bool);
    int revision() const { return m_revision; }
    double milliseconds() const { return m_milliseconds; }
    QString summary() const;
    QString lesson() const;
    QString pipeline() const;
    QString diagnosticTitle() const;
    QString matrixText() const { return m_matrixText; }
    QString pixelText() const { return m_pixelText; }
    Q_INVOKABLE void reset();
    Q_INVOKABLE void orbit(float dx, float dy);
    Q_INVOKABLE void inspectPixel(int x, int y);
    Q_INVOKABLE void renderNow();
signals:
    void stateChanged();
    void frameChanged();
    void pixelChanged();
private:
    void changed();
    FrameProvider *m_provider;
    QTimer m_renderTimer, m_animation;
    int m_stage = 0, m_preset = 0, m_shading = 2, m_filter = 1, m_resolution = 360, m_revision = 0;
    float m_angle = 20, m_modelX = 0, m_modelZ = 0, m_modelScale = 1;
    float m_yaw = 0, m_elevation = 10, m_distance = 9, m_projection = 1.3f, m_near = .35f;
    float m_lightX = -3, m_lightY = 6, m_strength = 1, m_bias = .025f;
    float m_orthoSize = 12;
    bool m_clipping = true, m_depth = true, m_culling = true, m_reverse = false;
    bool m_perspective = true, m_effect = true, m_pcf = true;
    bool m_orthographic = false;
    double m_milliseconds = 0;
    Soft3D::Result m_result;
    QString m_effectDescription, m_matrixText;
    QString m_pixelText = QStringLiteral("移动指针检查像素、物体编号与深度");
};
