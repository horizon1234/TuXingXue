#include "Core/GraphicsSetup.h"
#include "UiActions.h"
#include "Core/Reader.h"

#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QtTest>

class LabTest : public QObject, private UiActions
{
    Q_OBJECT
    Reader reader;
    QQmlApplicationEngine engine;
private slots:
    void initTestCase()
    {
        QQuickStyle::setStyle("Basic");
        qmlRegisterType<LabView>("GraphicsLab", 1, 0, "LabView");
        qmlRegisterSingletonInstance("GraphicsLab", 1, 0, "Reader", &reader);
        engine.load(QUrl("qrc:/Ui/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        window->setPosition(-4000, -4000);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QTest::qWait(300);
        capture("Catalog");
    }

    void navigate()
    {
        const int counts[] = {5, 4, 4, 4, 3, 5, 4, 3, 3, 4, 4, 4, 6, 4, 5};
        for (int chapter = 2; chapter <= 16; ++chapter) {
            if (chapter == 8 || chapter == 14) {
                QVERIFY(click(chapter == 8 ? "group1" : "group2"));
                QTest::qWait(130);
                capture(chapter == 8 ? "Catalog2" : "Catalog3");
            }
            const QString number = QString::number(chapter);
            QVERIFY(click("card" + number));
            auto *view = qobject_cast<LabView *>(item("viewport"));
            QVERIFY(view);
            QTRY_VERIFY(!view->device().isEmpty());
            qInfo() << chapter << view->device();
            for (int i = 0; i < counts[chapter - 2]; ++i) {
                const QString index = QString::number(i);
                QVERIFY(click("lesson" + index));
                QCOMPARE(view->frame().chapter, chapter);
                QCOMPARE(view->frame().lesson, i);
                const auto image = capture("Lab" + number + index);
                QVERIFY2(view->error().isEmpty(), qPrintable(view->error()));
                QVERIFY2(hasContent(view, image), qPrintable(number + "." + index));
            }
            QVERIFY(click("tab1"));
            capture("Notes" + number);
            QVERIFY(item("intro"));
            QVERIFY(click("tab2"));
            capture("Sources" + number);
            QVERIFY(item("listing"));
            QVERIFY(click("home"));
        }
    }

    void interaction()
    {
        // 直接从侧栏跨章，检查暂停、滚动、源码跳转和读完笔记后还原实验。
        QVERIFY(click("chapter2"));
        QVERIFY(click("lesson4"));
        QVERIFY(click("playPause"));
        auto *view = qobject_cast<LabView *>(item("viewport"));
        QVERIFY(view);
        const float paused = view->frame().time;
        QTest::qWait(80);
        QCOMPARE(view->frame().time, paused);
        QVERIFY(click("offset"));
        QVERIFY(qAbs(view->frame().value("offset")) < 0.03f);
        QVERIFY(click("chapter7"));
        QVERIFY(click("diffuse"));
        QVERIFY(click("tab1"));
        auto *readerPage = item("reader");
        QVERIFY(readerPage);
        // 笔记中的相对路径只打开编译进资源的文件。
        QVERIFY(QMetaObject::invokeMethod(readerPage, "follow",
                Q_ARG(QVariant, QVariant("source:Chapter07/Ads.glsl"))));
        QTRY_VERIFY(item("listing"));
        QCOMPARE(item("listing")->property("text").toString(), reader.source("Chapter07/Ads.glsl"));
        QVERIFY(click("tab0"));
        view = qobject_cast<LabView *>(item("viewport"));
        QVERIFY(view && !view->frame().enabled("diffuse"));
        QVERIFY(click("reset"));
        QVERIFY(view->frame().enabled("diffuse"));
        window->resize(960, 590);
        QTest::qWait(180);
        capture("Compact");
        QVERIFY(click("home"));
        capture("CompactHome");
        QVERIFY(click("group2"));
        QTest::qWait(140);
        capture("CompactGroup");
        QVERIFY(click("direct16-4"));
        auto *glass = qobject_cast<LabView *>(item("viewport"));
        QVERIFY(glass && glass->frame().chapter == 16 && glass->frame().lesson == 4);
        capture("CompactGlass");
        QVERIFY(click("chapter12"));
        QVERIFY(click("lesson3"));
        auto *patch = qobject_cast<LabView *>(item("viewport"));
        QVERIFY(patch && patch->frame().chapter == 12 && patch->error().isEmpty());
    }

    void resources()
    {
        for (int n = 2; n <= 16; ++n) {
            QVERIFY2(reader.notes(n).contains("## "), qPrintable(reader.notes(n).left(120)));
            QVERIFY(QFile::exists(QStringLiteral(":/Notes/Chapter%1.svg").arg(n, 2, 10, QChar('0'))));
            for (const auto &path : reader.sources(n))
                QVERIFY(reader.source(path).size() > 50);
            const QRegularExpression link(R"(source:([^)]+))");
            auto matches = link.globalMatch(reader.notes(n));
            while (matches.hasNext()) {
                const auto file = matches.next().captured(1);
                QVERIFY2(QFile::exists(":/" + file), qPrintable(file));
            }
        }
    }
};

// 应用和界面测试共用相同的版本选择逻辑。
int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    configureGraphics();
    LabTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "LabTest.moc"
