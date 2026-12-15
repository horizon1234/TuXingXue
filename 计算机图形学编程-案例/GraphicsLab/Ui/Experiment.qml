import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import GraphicsLab 1.0

ColumnLayout {
    id: lab
    required property Course course
    spacing: 16

    RowLayout {
        spacing: 8
        Repeater {
            model: lab.course.chapter.lessons
            Choice {
                required property int index
                required property var modelData
                text: (index + 1) + "   " + modelData.name
                font.pixelSize: lab.width < 915 ? 13 : 14
                objectName: "lesson" + index
                highlighted: lab.course.index === index
                onClicked: lab.course.select(index)
            }
        }
    }
    RowLayout {
        spacing: 16
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 12
            color: "#101c30"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 12
                RowLayout {
                    Label {
                        Layout.fillWidth: true
                        text: viewport.device
                        font.pixelSize: 12
                        color: "#9daecb"
                        elide: Text.ElideRight
                    }
                    Label {
                        text: Math.round(viewport.width * Screen.devicePixelRatio) + " × "
                              + Math.round(viewport.height * Screen.devicePixelRatio)
                        font.pixelSize: 12
                        color: "#9daecb"
                    }
                }
                LabView {
                    id: viewport
                    objectName: "viewport"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    frameState: ({ chapter: lab.course.number, lesson: lab.course.index,
                              parameters: lab.course.parameters, time: lab.course.time })

                    // 着色器错误直接显示文件名和编译日志，调试无需切到控制台。
                    Rectangle {
                        anchors.fill: parent
                        visible: viewport.error.length > 0
                        color: "#281e2a"
                        Label {
                            anchors.fill: parent
                            anchors.margins: 14
                            text: viewport.error
                            textFormat: Text.PlainText
                            color: "#ffbab4"
                            wrapMode: Text.Wrap
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        color: "#cddfff"
                        wrapMode: Text.Wrap
                        font.pixelSize: 13
                        text: lab.course.readout
                    }
                    Choice {
                        dark: true
                        visible: lab.course.lesson.animated
                        text: lab.course.speed + "×"
                        onClicked: lab.course.speed = lab.course.speed === 2 ? 0.5 : lab.course.speed * 2
                    }
                    Choice {
                        objectName: "playPause"
                        highlighted: true
                        visible: lab.course.lesson.animated
                        text: lab.course.playing ? "暂停" : "播放"
                        onClicked: lab.course.playing = !lab.course.playing
                    }
                }
            }
        }
        Inspector {
            Layout.preferredWidth: Math.min(380, Math.max(318, lab.width * 0.34))
            Layout.minimumWidth: 318
            Layout.fillHeight: true
            course: lab.course
        }
    }

    // 静态实验不消耗连续重绘的开销。拖动窗口造成的极长帧不计入动画时间。
    FrameAnimation {
        running: lab.visible && lab.course.playing && lab.course.lesson.animated
        onTriggered: lab.course.advance(Math.min(frameTime, 0.1))
    }
}
