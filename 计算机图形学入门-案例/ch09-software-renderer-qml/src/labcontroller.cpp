#include "labcontroller.h"
#ifdef RASTER_EFFECTS
#include "effects.h"
#endif
#include <QElapsedTimer>
#include <QMutexLocker>
#include <QtMath>
#include <algorithm>
#include <cmath>

FrameProvider::FrameProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}
QImage FrameProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    QMutexLocker lock(&m_mutex);
    const QImage image = id.startsWith(QStringLiteral("diagnostic")) ? m_diagnostic : m_frame;
    if (size) *size = image.size();
    return requestedSize.isValid() ? image.scaled(requestedSize, Qt::KeepAspectRatio, Qt::FastTransformation) : image;
}
void FrameProvider::publish(const QImage &frame, const QImage &diagnostic)
{
    QMutexLocker lock(&m_mutex);
    m_frame = frame; m_diagnostic = diagnostic;
}
LabController::LabController(FrameProvider *provider, QObject *parent) : QObject(parent), m_provider(provider)
{
    m_renderTimer.setSingleShot(true); m_renderTimer.setInterval(0);
    connect(&m_renderTimer, &QTimer::timeout, this, &LabController::renderNow);
    m_animation.setInterval(60);
    connect(&m_animation, &QTimer::timeout, this, [this] { setAngle(m_angle >= 179 ? -180 : m_angle + 2); });
    renderNow();
}
bool LabController::extended() const {
#ifdef RASTER_EFFECTS
    return true;
#else
    return false;
#endif
}
QStringList LabController::stageNames() const
{
    return extended() ? QStringList{QStringLiteral("15.1 法线贴图"), QStringLiteral("15.2 环境映射"),
                                    QStringLiteral("15.3 模板阴影"), QStringLiteral("15.3 阴影贴图")}
                      : QStringList{QStringLiteral("09 透视投影"), QStringLiteral("10 场景变换"),
                                    QStringLiteral("11 裁剪"), QStringLiteral("12 隐藏表面"),
                                    QStringLiteral("13 着色"), QStringLiteral("14 纹理")};
}
void LabController::changed() { emit stateChanged(); if (!m_renderTimer.isActive()) m_renderTimer.start(); }
void LabController::setStage(int value)
{
    value = std::clamp(value, 0, extended() ? 3 : 5);
    if (value == m_stage) return;
    m_stage = value;
    // Each chapter opens a scene that exposes its own problem; manual scene changes remain available.
    m_preset = !extended() && value == 2 ? 2 : !extended() && value == 3 ? 1 : !extended() && value == 5 ? 3 : 0;
    if (value == 2 && !extended()) { m_distance = 4; m_elevation = 5; m_near = 1.2f; }
    else { m_distance = 9; m_elevation = 10; m_near = .35f; }
    changed();
}
void LabController::setPreset(int value) { value=std::clamp(value,0,3); if(value!=m_preset){m_preset=value;changed();} }
#define FLOAT_SETTER(Name, member, low, high) \
void LabController::set##Name(float v) { if(!std::isfinite(v))return; v=std::clamp(v, float(low), float(high)); if(!qFuzzyCompare(v,member)){member=v;changed();} }
FLOAT_SETTER(Angle, m_angle, -180, 180)
FLOAT_SETTER(ModelX, m_modelX, -4, 4)
FLOAT_SETTER(ModelZ, m_modelZ, -5, 5)
FLOAT_SETTER(ModelScale, m_modelScale, .3, 2)
FLOAT_SETTER(Yaw, m_yaw, -180, 180)
FLOAT_SETTER(Elevation, m_elevation, -45, 75)
FLOAT_SETTER(Distance, m_distance, 2, 18)
FLOAT_SETTER(Projection, m_projection, .45, 2.5)
FLOAT_SETTER(NearPlane, m_near, .1, 4)
FLOAT_SETTER(LightX, m_lightX, -8, 8)
FLOAT_SETTER(LightY, m_lightY, 1, 10)
FLOAT_SETTER(Strength, m_strength, 0, 2)
FLOAT_SETTER(Bias, m_bias, 0, .2)
FLOAT_SETTER(OrthoSize, m_orthoSize, 4, 24)
#undef FLOAT_SETTER
#define BOOL_SETTER(Name, member) void LabController::set##Name(bool v){if(v!=member){member=v;changed();}}
BOOL_SETTER(Clipping,m_clipping)
BOOL_SETTER(DepthTest,m_depth)
BOOL_SETTER(Culling,m_culling)
BOOL_SETTER(ReverseOrder,m_reverse)
BOOL_SETTER(PerspectiveCorrect,m_perspective)
BOOL_SETTER(EffectEnabled,m_effect)
BOOL_SETTER(Pcf,m_pcf)
BOOL_SETTER(Orthographic,m_orthographic)
#undef BOOL_SETTER
void LabController::setShading(int v){v=std::clamp(v,0,2);if(v!=m_shading){m_shading=v;changed();}}
void LabController::setFilter(int v){v=std::clamp(v,0,3);if(v!=m_filter){m_filter=v;changed();}}
void LabController::setResolution(int v){v=std::clamp(v,180,640);if(v!=m_resolution){m_resolution=v;changed();}}
void LabController::setAnimating(bool value)
{
    if (value == animating()) return;
    if (value) m_animation.start(); else m_animation.stop();
    emit stateChanged();
}
void LabController::orbit(float dx,float dy){ setYaw(m_yaw+dx);setElevation(m_elevation+dy); }
void LabController::reset()
{
    setAnimating(false);
    m_angle=20;m_modelX=0;m_modelZ=0;m_modelScale=1;m_yaw=0;m_elevation=10;m_distance=9;
    m_projection=1.3f;m_near=.35f;m_clipping=m_depth=m_culling=m_perspective=m_effect=m_pcf=true;
    m_reverse=false;m_shading=2;m_filter=1;m_lightX=-3;m_lightY=6;m_strength=1;m_bias=.025f;m_orthographic=false;m_orthoSize=12;
    m_preset= !extended()&&m_stage==2?2:!extended()&&m_stage==3?1:!extended()&&m_stage==5?3:0;
    if(!extended()&&m_stage==2){m_distance=4;m_elevation=5;m_near=1.2f;}
    changed();
}
void LabController::renderNow()
{
    m_renderTimer.stop();
    QElapsedTimer timer;timer.start();
    Soft3D::Settings settings;
    settings.width=settings.height=m_resolution;
    const float yaw=qDegreesToRadians(m_yaw), elevation=qDegreesToRadians(m_elevation);
    settings.camera.target={0,0,3};
    settings.camera.position=settings.camera.target+QVector3D(-std::sin(yaw)*std::cos(elevation)*m_distance,
                                      std::sin(elevation)*m_distance,-std::cos(yaw)*std::cos(elevation)*m_distance);
    settings.projectionDistance=m_projection; settings.nearPlane=m_near;
    settings.clipping=m_clipping;settings.depthTest=m_depth;settings.culling=m_culling;
    settings.perspectiveCorrect=m_perspective;settings.filter=static_cast<Soft3D::Filter>(m_filter);
    settings.orthographic=m_orthographic;settings.orthoSize=m_orthoSize;
    settings.lightPosition={m_lightX,m_lightY,-2};
    settings.shading=extended()?Soft3D::Shading::Phong:m_stage<3?Soft3D::Shading::Wireframe:
                     m_stage==3?Soft3D::Shading::Flat:m_stage==5?Soft3D::Shading::Texture:
                     m_shading==0?Soft3D::Shading::Flat:m_shading==1?Soft3D::Shading::Gouraud:Soft3D::Shading::Phong;
    auto scene=Soft3D::demoScene(m_preset,0);
    if(!extended()&&m_stage==0){
        auto first=std::find_if(scene.instances.begin(),scene.instances.end(),[](const auto&i){return i.objectId>0;});
        if(first!=scene.instances.end()){auto instance=*first;scene.instances={instance};}
    }
    for(auto &instance:scene.instances){
        if(instance.objectId>0){instance.position+=QVector3D(m_modelX,0,m_modelZ);
            instance.rotation.setY(instance.rotation.y()+m_angle);instance.scale*=m_modelScale;}
    }
    if(m_reverse){std::reverse(scene.instances.begin(),scene.instances.end());for(auto&mesh:scene.models)std::reverse(mesh.faces.begin(),mesh.faces.end());}
    QImage diagnostic;
    m_effectDescription.clear();
#ifdef RASTER_EFFECTS
    Effects::Settings effect;
    effect.mode=m_stage;effect.strength=m_strength;effect.bias=m_bias;effect.enabled=m_effect;effect.pcf=m_pcf;
    auto result=Effects::render(scene,settings,effect);
    m_result=std::move(result.frame);diagnostic=result.diagnostic;m_effectDescription=result.description;
#else
    m_result=Soft3D::render(scene,settings);
    diagnostic=Soft3D::depthImage(m_result);
#endif
    if(diagnostic.isNull())diagnostic=Soft3D::depthImage(m_result);
    m_milliseconds=timer.nsecsElapsed()/1000000.0;
    QMatrix4x4 matrix;
    auto first=std::find_if(scene.instances.begin(),scene.instances.end(),[](const auto&i){return i.objectId==1;});
    if(first!=scene.instances.end()){
        matrix.translate(first->position);matrix.rotate(first->rotation.z(),0,0,1);
        matrix.rotate(first->rotation.y(),0,1,0);matrix.rotate(first->rotation.x(),1,0,0);matrix.scale(first->scale);
    }
    m_matrixText=QStringLiteral("M = T · Rz · Ry · Rx · S\n");
    for(int row=0;row<4;++row){for(int col=0;col<4;++col)m_matrixText+=QString::number(matrix(row,col),'f',2).rightJustified(7);if(row<3)m_matrixText+='\n';}
    m_provider->publish(m_result.image,diagnostic);++m_revision;emit frameChanged();
}
QString LabController::summary() const
{
    const auto&s=m_result.statistics;
    return QStringLiteral("输入 %1 三角形  ·  裁剪后 %2  ·  光栅化 %3\n写入 %4 像素  ·  深度拒绝 %5%6")
        .arg(s.inputTriangles).arg(s.clippedTriangles).arg(s.rasterizedTriangles).arg(s.shadedPixels).arg(s.depthRejected)
        .arg(m_effectDescription.isEmpty()?QString():"\n"+m_effectDescription);
}
QString LabController::lesson() const
{
    if(extended())return QStringList{
        QStringLiteral("法线贴图：纹理提供切空间法线，经 TBN 变换参与逐像素光照；改变的是受光方向，不是轮廓。"),
        QStringLiteral("环境映射：反射视线向量，再查找六面立方体纹理；它近似远处环境，不追踪场景中的反射交点。"),
        QStringLiteral("模板阴影：封闭阴影体通过深度失败计数更新 stencil；非零位置屏蔽直接光。"),
        QStringLiteral("阴影贴图：先从方向光视角渲染正交深度图，再比较接收点深度；PCF 过滤可见性，bias 抑制自阴影。")}[m_stage];
    return QStringList{
        QStringLiteral("透视投影：x′ = d·x/z，y′ = d·y/z。改变相机距离与投影距离，观察近大远小和视野。"),
        QStringLiteral("场景变换：模型实例经过缩放、旋转、平移，再转换到相机空间；模型数据由多个实例共享。"),
        QStringLiteral("裁剪：在相机空间按近、远、左右、上下平面裁剪多边形，同时插值新顶点属性，之后再做透视除法。"),
        QStringLiteral("隐藏表面：在像素中心插值 1/z，通过深度缓冲决定可见表面；反转绘制顺序可检查结果。"),
        QStringLiteral("着色：Flat 每面计算光照，Gouraud 插值顶点亮度，Phong 插值法线后逐像素计算光照。"),
        QStringLiteral("纹理：正确插值 u/z、v/z 和 1/z；滤波与 Mipmap 分别处理放大块状感和远处采样混叠。")}[m_stage];
}
QString LabController::pipeline() const
{
    return extended()?QStringLiteral("模型 → 相机 → 裁剪 → 光栅化 → 深度测试 → 扩展着色")
                     :QStringLiteral("模型 M → 相机 V → 裁剪 → 投影 → 覆盖 → 深度 → 着色");
}
QString LabController::diagnosticTitle() const
{
    return extended()?QStringList{QStringLiteral("切空间法线图"),QStringLiteral("立方体环境图"),QStringLiteral("模板阴影掩码"),QStringLiteral("光源深度图")}[m_stage]
                     :QStringLiteral("相机深度图 · 亮色较近");
}
void LabController::inspectPixel(int x,int y)
{
    if(x<0||y<0||x>=m_result.image.width()||y>=m_result.image.height())return;
    const int i=y*m_result.image.width()+x; const QColor color=m_result.image.pixelColor(x,y);
    const float inverse=i<int(m_result.inverseDepth.size())?m_result.inverseDepth[i]:0;
    const int id=i<int(m_result.objectIds.size())?m_result.objectIds[i]:-1;
    m_pixelText=QStringLiteral("(%1,%2)  RGB %3/%4/%5  ·  ID %6  ·  z=%7")
        .arg(x).arg(y).arg(color.red()).arg(color.green()).arg(color.blue()).arg(id)
        .arg(inverse>0?QString::number(1/inverse,'f',3):QStringLiteral("∞"));emit pixelChanged();
}
