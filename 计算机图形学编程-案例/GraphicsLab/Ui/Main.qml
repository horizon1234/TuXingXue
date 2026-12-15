import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

ApplicationWindow {
    id: window
    title: "计算机图形学编程  ·  OpenGL 实验室"
    visible: true
    width: Math.min(1360, Screen.desktopAvailableWidth - 44)
    height: Math.min(850, Screen.desktopAvailableHeight - 70)
    minimumWidth: 960
    minimumHeight: 590
    color: "#f4f6fb"
    font.family: Qt.platform.os === "windows" ? "Microsoft YaHei UI" : "sans-serif"
    font.pixelSize: 14
    palette.highlight: "#325bef"
    palette.windowText: "#162342"
    palette.text: "#162342"
    palette.link: "#244edf"

    Course { id: book; objectName: "course" }
    // 从笔记或代码返回实验时，仍在刚才的实验进度。
    Shortcut {
        sequence: "Escape"
        onActivated: {
            if (book.tab !== 0) book.tab = 0
            else book.home = true
        }
    }
    Shortcut {
        sequence: "Space"
        enabled: !book.home && book.tab === 0 && book.lesson.animated
        onActivated: book.playing = !book.playing
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0
        Sidebar {
            course: book
            compact: window.width < 1170
            Layout.fillHeight: true
        }
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumWidth: 0
            Layout.margins: window.width > 1200 ? 30 : 20
            currentIndex: book.home ? 0 : 1
            Catalog { course: book }
            Workspace { course: book }
        }
    }
}
