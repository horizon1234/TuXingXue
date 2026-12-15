#include "Core/LabView.h"
#include "Core/GraphicsSetup.h"
#include "Core/Reader.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    configureGraphics();
    QQuickStyle::setStyle("Basic");
    qmlRegisterType<LabView>("GraphicsLab", 1, 0, "LabView");
    Reader reader;
    qmlRegisterSingletonInstance("GraphicsLab", 1, 0, "Reader", &reader);

    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/Ui/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;
    return app.exec();
}
