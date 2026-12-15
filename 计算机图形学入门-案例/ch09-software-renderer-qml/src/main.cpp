#include "labcontroller.h"
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTimer>
#include <functional>
#include <cmath>

int main(int argc,char *argv[])
{
    QGuiApplication app(argc,argv);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
#ifdef RASTER_EFFECTS
    app.setApplicationName(QStringLiteral("RasterEffects"));
#else
    app.setApplicationName(QStringLiteral("SoftwareRasterLab"));
#endif
    app.setOrganizationName(QStringLiteral("GraphicsStudy"));
    QCommandLineParser parser;parser.addHelpOption();
    parser.setApplicationDescription(QStringLiteral("软件光栅化教学演示"));
    parser.addOptions({
        {"stage","Chapter/effect index (0..5 / 0..3)","index","0"},
        {"preset","Scene index (0..3)","index"}, {"angle","Model rotation degrees","degrees"},
        {"yaw","Camera orbit degrees","degrees"},{"elevation","Camera elevation degrees","degrees"},
        {"distance","Camera distance (2..18)","distance"},{"projection","Projection distance (.45..2.5)","distance"},
        {"near","Near clipping distance (.1..4)","distance"},{"model-z","Model translation Z (-5..5)","distance"},
        {"depth","Depth test (0/1)","bool"},{"cull","Backface culling (0/1)","bool"},
        {"clip","Full clipping (0/1)","bool"},{"reverse","Reverse draw order (0/1)","bool"},
        {"perspective","Perspective-correct UV (0/1)","bool"},{"filter","Texture filter (0..3)","index"},
        {"orthographic","Orthographic camera (0/1)","bool"},{"ortho-size","Orthographic vertical span (4..24)","size"},
        {"shading","Flat/Gouraud/Phong (0..2)","index"},{"resolution","Square render size (180..640)","pixels"},
        {"enabled","Enable extension effect (0/1)","bool"},{"pcf","PCF filtering (0/1)","bool"},
        {"bias","Shadow bias (0..0.2)","distance"},{"strength","Effect strength (0..2)","value"},
        {"light-x","Light X (-8..8)","position"},{"light-y","Light Y (1..10)","position"},
        {"size","Window size, e.g. 1100x740","WxH"},
        {"screenshot","Save screenshot and exit","path"}
        ,{"diagnostic","Show the intermediate image in the main viewport"}
    });parser.process(app);
    auto *provider=new FrameProvider;
    LabController controller(provider);
    auto applyNumber=[&](const QString&name,float minimum,float maximum,const std::function<void(float)>&set,bool integer=false){
        if(!parser.isSet(name))return true;
        bool ok=false;const double v=parser.value(name).toDouble(&ok);
        if(!ok||!std::isfinite(v)||v<minimum||v>maximum||(integer&&std::floor(v)!=v)){
            qCritical().noquote()<<"Invalid --"+name+": expected "+QString::number(minimum)+".."+QString::number(maximum);return false;}
        set(v);return true;
    };
    bool valid=applyNumber("stage",0,controller.extended()?3:5,[&](float v){controller.setStage(v);},true);
#define NUMBER(name,low,high,setter) valid=applyNumber(name,low,high,[&](float v){controller.setter(v);})&&valid
#define INTEGER(name,low,high,setter) valid=applyNumber(name,low,high,[&](float v){controller.setter(int(v));},true)&&valid
    INTEGER("preset",0,3,setPreset);NUMBER("angle",-180,180,setAngle);NUMBER("yaw",-180,180,setYaw);
    NUMBER("elevation",-45,75,setElevation);NUMBER("distance",2,18,setDistance);NUMBER("projection",.45,2.5,setProjection);
    NUMBER("near",.1,4,setNearPlane);NUMBER("model-z",-5,5,setModelZ);
    INTEGER("depth",0,1,setDepthTest);INTEGER("cull",0,1,setCulling);INTEGER("clip",0,1,setClipping);
    INTEGER("reverse",0,1,setReverseOrder);INTEGER("perspective",0,1,setPerspectiveCorrect);
    INTEGER("orthographic",0,1,setOrthographic);NUMBER("ortho-size",4,24,setOrthoSize);
    INTEGER("filter",0,3,setFilter);INTEGER("shading",0,2,setShading);INTEGER("resolution",180,640,setResolution);
    INTEGER("enabled",0,1,setEffectEnabled);INTEGER("pcf",0,1,setPcf);NUMBER("bias",0,.2,setBias);NUMBER("strength",0,2,setStrength);
    NUMBER("light-x",-8,8,setLightX);NUMBER("light-y",1,10,setLightY);
#undef NUMBER
#undef INTEGER
    if(!valid){delete provider;return 2;}
    controller.renderNow();
    QQmlApplicationEngine engine;engine.addImageProvider(QStringLiteral("software"),provider);
    engine.rootContext()->setContextProperty(QStringLiteral("lab"),&controller);
    engine.loadFromModule(QStringLiteral("RasterLearning"),QStringLiteral("Main"));
    if(engine.rootObjects().isEmpty())return 1;
    auto *window=qobject_cast<QQuickWindow*>(engine.rootObjects().first());if(!window)return 1;
    if(parser.isSet("diagnostic"))window->setProperty("showDiagnostic",true);
    if(parser.isSet("size")){
        const auto match=QRegularExpression(QStringLiteral("^(\\d+)x(\\d+)$")).match(parser.value("size"));
        const int width=match.captured(1).toInt(),height=match.captured(2).toInt();
        if(!match.hasMatch()||width<1100||height<740||width>3840||height>2160)return 2;
        window->resize(width,height);
    }
    if(parser.isSet("screenshot")){
        const QString path=QFileInfo(parser.value("screenshot")).absoluteFilePath();
        if(!QDir().mkpath(QFileInfo(path).absolutePath()))return 2;
        QTimer::singleShot(800,window,[window,path]{QCoreApplication::exit(window->grabWindow().save(path)?0:2);});
    }
    return app.exec();
}
