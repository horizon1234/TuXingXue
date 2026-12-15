#include "rastercontroller.h"
#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <iostream>
#include <limits>
#include <stdexcept>

void require(bool condition, const char *message)
{
    if (!condition) throw std::runtime_error(message);
}
int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    try {
        RasterController c;
        require(c.vertices().size() == 2 && c.visibleSteps() == c.totalSteps(), "Initial complete line");
        c.setMode(2);
        require(c.vertices().size() == 3, "Triangle vertex model");
        c.setSelectedVertex(2);
        c.setMode(0);
        require(c.selectedVertex() == 0 && c.vertices().size() == 2, "Selection after mode change");
        c.setMode(2);
        c.setVisibleSteps(12);
        c.setSelectedX(-50);
        require(c.visibleSteps() == 12, "Edits should preserve partial progression");
        c.showAll();
        c.setSelectedY(-40);
        require(c.visibleSteps() == c.totalSteps(), "Complete view should remain complete after editing");
        c.moveVertex(0, -100, 100);
        require(c.selectedX() == -64 && c.selectedY() == 63, "Coordinate limits");
        c.setSelectedIntensity(std::numeric_limits<double>::quiet_NaN());
        require(c.selectedIntensity() >= 0 && c.selectedIntensity() <= 1, "Reject non-finite intensity");
        for (int mode = 0; mode < 3; ++mode) for (int preset = 0; preset < 6; ++preset) {
            c.setMode(mode); c.applyPreset(preset);
            require(c.totalSteps() > 0 && !c.image().isNull(), "Every preset must render");
            require(c.visibleSteps() == c.totalSteps(), "Presets show complete result");
        }
        c.setMode(0); c.applyPreset(5); // 单点播放必须能结束，而不是留下仍在运行的定时器。
        c.setPlaybackInterval(16);
        QEventLoop loop;
        QObject::connect(&c, &RasterController::playingChanged, &loop, [&] { if (!c.playing()) loop.quit(); });
        QTimer::singleShot(1000, &loop, &QEventLoop::quit);
        c.togglePlayback();
        require(c.playing() && c.visibleSteps() == 0, "Replay should restart at zero");
        loop.exec();
        require(!c.playing() && c.visibleSteps() == c.totalSteps(), "Playback should finish automatically");
        c.rewind(); c.stepForward(); c.stepBack();
        require(c.visibleSteps() == 0, "Step controls");
    } catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
    std::cout << "PASS: selection, edits, presets, playback and progression\n";
    return 0;
}
