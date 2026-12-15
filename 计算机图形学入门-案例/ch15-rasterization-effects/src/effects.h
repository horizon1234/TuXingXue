#pragma once
#include "softwarerenderer.h"
#include <QString>

namespace Effects {
enum Mode { NormalMapping = 0, Environment = 1, StencilShadows = 2, ShadowMapping = 3 };
struct Settings {
    int mode = 0;
    float strength = 1;
    float bias = .025f;
    bool enabled = true;
    bool pcf = true;
    bool diagnostic = false;
};
struct Result {
    Soft3D::Result frame;
    QImage diagnostic;
    QString description;
    int shadowPixels = 0;
};
Result render(const Soft3D::Scene &, const Soft3D::Settings &, const Settings &);

// Helpers are public so the mathematical invariants can be tested separately.
QVector3D normalMapVector(const QVector2D &uv, float strength);
QVector3D tangentToWorld(const QVector3D &sample, const QVector3D &normal,
                       const QVector3D &tangent, const QVector3D &bitangent);
QVector3D reflectedDirection(const QVector3D &incident, const QVector3D &normal);
struct CubeCoordinate { int face = 0; QVector2D uv; }; // +X, -X, +Y, -Y, +Z, -Z
CubeCoordinate cubeCoordinate(const QVector3D &direction);
QColor sampleEnvironment(const QVector3D &direction);
} // namespace Effects
