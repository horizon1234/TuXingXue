#include "rastercanvas.h"
#include "rastercontroller.h"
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
#include <cmath>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("RasterLab2D"));
    app.setOrganizationName(QStringLiteral("GraphicsStudy"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("第 6–8 章：直线、三角形填充与强度插值"));
    parser.addHelpOption();
    parser.addOptions({
        {QStringLiteral("mode"), QStringLiteral("0 直线，1 填充三角形，2 着色三角形。"), QStringLiteral("index"), QStringLiteral("0")},
        {QStringLiteral("preset"), QStringLiteral("几何预设，取值 0..5。"), QStringLiteral("index"), QStringLiteral("0")},
        {QStringLiteral("step"), QStringLiteral("已绘制的步骤数；省略则完整绘制。"), QStringLiteral("count")},
        {QStringLiteral("zoom"), QStringLiteral("画布放大倍数，取值 1..6。"), QStringLiteral("factor"), QStringLiteral("1")},
        {QStringLiteral("size"), QStringLiteral("窗口大小，例如 1100x720。"), QStringLiteral("WxH")},
        {QStringLiteral("screenshot"), QStringLiteral("保存窗口截图并退出。"), QStringLiteral("path")}
    });
    parser.process(app);
    auto integer = [&parser](const QString &name, int min, int max, int *value) {
        bool valid = false;
        *value = parser.value(name).toInt(&valid);
        if (!valid || *value < min || *value > max) {
            qCritical().noquote() << "Invalid --" + name + ": expected " + QString::number(min) + ".." + QString::number(max);
            return false;
        }
        return true;
    };
    int mode = 0;
    int preset = 0;
    if (!integer(QStringLiteral("mode"), 0, 2, &mode) || !integer(QStringLiteral("preset"), 0, 5, &preset)) return 2;
    bool zoomValid = false;
    const double zoom = parser.value(QStringLiteral("zoom")).toDouble(&zoomValid);
    if (!zoomValid || !std::isfinite(zoom) || zoom < 1 || zoom > 6) { qCritical("Invalid --zoom: expected 1..6"); return 2; }

    RasterController controller;
    controller.setMode(mode);
    controller.applyPreset(preset);
    if (parser.isSet(QStringLiteral("step"))) {
        int step = 0;
        if (!integer(QStringLiteral("step"), 0, controller.totalSteps(), &step)) return 2;
        controller.setVisibleSteps(step);
    }

    qmlRegisterType<RasterCanvas>("RasterLab.Canvas", 1, 0, "RasterCanvas");
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("lab"), &controller);
    engine.loadFromModule(QStringLiteral("Chapter06Rasterization"), QStringLiteral("Main"));
    if (engine.rootObjects().isEmpty()) return 1;
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (!window) return 1;
    if (parser.isSet(QStringLiteral("size"))) {
        const auto match = QRegularExpression(QStringLiteral("^(\\d+)x(\\d+)$")).match(parser.value(QStringLiteral("size")));
        const int width = match.captured(1).toInt();
        const int height = match.captured(2).toInt();
        if (!match.hasMatch() || width < 1100 || height < 720 || width > 3840 || height > 2160) { qCritical("Invalid --size"); return 2; }
        window->resize(width, height);
    }
    if (auto *canvas = window->findChild<RasterCanvas *>(QStringLiteral("pixelCanvas"))) canvas->setZoom(zoom);
    if (parser.isSet(QStringLiteral("screenshot"))) {
        const QString path = QFileInfo(parser.value(QStringLiteral("screenshot"))).absoluteFilePath();
        if (!QDir().mkpath(QFileInfo(path).absolutePath())) return 2;
        QTimer::singleShot(800, window, [window, path] {
            const bool saved = window->grabWindow().save(path);
            if (!saved) qCritical().noquote() << "Could not save screenshot:" << path;
            QCoreApplication::exit(saved ? 0 : 2);
        });
    }
    return app.exec();
}
