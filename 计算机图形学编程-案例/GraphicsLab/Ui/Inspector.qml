import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: panel
    required property Course course
    readonly property var lesson: course.lesson
    onLessonChanged: scroll.contentItem.contentY = 0
    color: "white"
    border.color: "#dde4ee"
    radius: 12

    // 较矮的窗口可上下滚动，保证所有参数、观察题和关键代码都能读到。
    ScrollView {
        id: scroll
        anchors.fill: parent
        anchors.margins: 8
        clip: true
        contentWidth: availableWidth
        ColumnLayout {
            width: scroll.availableWidth - 24
            x: 12
            spacing: 12
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 6
                Label {
                    Layout.fillWidth: true
                    text: panel.lesson.section
                    font.bold: true
                    color: "#325ade"
                    font.pixelSize: 13
                }
                Choice {
                    objectName: "reset"
                    text: "重置"
                    implicitHeight: 30
                    onClicked: panel.course.reset()
                }
            }
            Label {
                Layout.fillWidth: true
                text: panel.lesson.title
                font.bold: true
                font.pixelSize: 18
                wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                text: panel.lesson.description
                wrapMode: Text.Wrap
                color: "#52617c"
                lineHeight: 1.25
            }
            Rectangle { color: "#e3e9f4"; implicitHeight: 1; Layout.fillWidth: true }
            Repeater {
                model: panel.lesson.controls
                Parameter {
                    required property var modelData
                    field: modelData
                    course: panel.course
                    Layout.fillWidth: true
                }
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: task.implicitHeight + 24
                radius: 7
                color: "#eaf1ff"
                Label {
                    id: task
                    width: parent.width - 24
                    x: 12; y: 12
                    text: "试一试　" + panel.lesson.observation
                    wrapMode: Text.Wrap
                    color: "#254b97"
                    lineHeight: 1.22
                }
            }
            Label { text: "关键代码"; font.bold: true; font.pixelSize: 13 }
            Rectangle {
                Layout.fillWidth: true
                Layout.bottomMargin: 10
                implicitHeight: snippet.implicitHeight + 24
                radius: 7
                color: "#f2f5f9"
                TextEdit {
                    id: snippet
                    width: parent.width - 24
                    x: 12; y: 12
                    readOnly: true
                    selectByMouse: true
                    font.family: "Consolas"
                    font.pixelSize: 13
                    wrapMode: TextEdit.Wrap
                    text: panel.lesson.code
                    color: "#304664"
                }
            }
        }
    }
}
