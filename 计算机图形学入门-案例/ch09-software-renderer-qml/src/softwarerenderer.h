#pragma once
#include <QColor>
#include <QImage>
#include <QMatrix4x4>
#include <QPointF>
#include <QVector2D>
#include <QVector3D>
#include <array>
#include <functional>
#include <vector>

namespace Soft3D {
struct Vertex { QVector3D position; QVector3D normal; QVector2D uv; };
struct Mesh { std::vector<Vertex> vertices; std::vector<std::array<int, 3>> faces; };
struct Instance {
    int model = 0;
    QVector3D position;
    QVector3D rotation;
    float scale = 1;
    QColor color{80, 150, 220};
    bool textured = false;
    int objectId = 0;
};
struct Scene { std::vector<Mesh> models; std::vector<Instance> instances; };
struct WorldTriangle { std::array<Vertex, 3> vertices; QColor color; bool textured = false; int objectId = 0; };
struct Camera { QVector3D position{0, 1.5f, -6}; QVector3D target{0, 0, 3}; };
enum class Shading { Wireframe, Flat, Gouraud, Phong, Texture, Depth };
enum class Filter { Nearest, Bilinear, Mipmap, Trilinear };
struct Settings {
    int width = 480;
    int height = 480;
    Camera camera;
    float projectionDistance = 1.3f;
    float nearPlane = .35f;
    float farPlane = 80;
    bool clipping = true;
    bool depthTest = true;
    bool culling = true;
    bool perspectiveCorrect = true;
    bool orthographic = false;
    float orthoSize = 12;
    Shading shading = Shading::Phong;
    Filter filter = Filter::Bilinear;
    QVector3D lightPosition{-3, 6, -2};
    QColor background{242, 246, 252};
};
struct Fragment {
    QVector3D worldPosition;
    QVector3D worldNormal;
    QVector3D viewDirection;
    QVector3D worldTangent;
    QVector3D worldBitangent;
    QVector2D uv;
    QColor baseColor; // Material/texture color before lighting.
    int objectId = 0;
    int x = 0;
    int y = 0;
};
struct Statistics {
    int inputTriangles = 0;
    int clippedTriangles = 0;
    int rasterizedTriangles = 0;
    int shadedPixels = 0;
    int depthRejected = 0;
};
struct Result {
    QImage image;
    std::vector<float> inverseDepth; // 0 means no surface; camera Z, not Euclidean distance.
    std::vector<int> objectIds;
    Statistics statistics;
};
using Shader = std::function<QColor(const Fragment &)>;

QVector3D toCamera(const QVector3D &point, const Camera &camera);
QPointF project(const QVector3D &cameraPoint, const Settings &settings);
std::vector<Vertex> clipPolygon(const std::vector<Vertex> &polygon, const QVector3D &normal, float d);
std::vector<WorldTriangle> flatten(const Scene &scene);
Mesh cube();
Mesh sphere(int longitude = 24, int latitude = 14);
Mesh plane();
Scene demoScene(int preset, float angle = 0);
float lighting(const QVector3D &point, const QVector3D &normal,
               const QVector3D &view, const QVector3D &lightPosition, float specular = 64);
QColor scaleColor(const QColor &color, float intensity);
QImage depthImage(const Result &result);
Result render(const Scene &scene, const Settings &settings, const Shader &shader = {});
} // namespace Soft3D
