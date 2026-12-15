import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: workspace
    required property Course course
    spacing: 18

    RowLayout {
        spacing: 6
        Label {
            Layout.rightMargin: 8
            text: workspace.course.chapterId
            font.pixelSize: 24
            font.bold: true
            color: "#365eed"
        }
        Label {
            Layout.fillWidth: true
            text: workspace.course.chapter.title
            font.bold: true
            font.pixelSize: 25
        }
        Repeater {
            model: ["交互实验", "精华笔记", "示例源码"]
            Choice {
                required property int index
                required property string modelData
                text: modelData
                objectName: "tab" + index
                highlighted: workspace.course.tab === index
                onClicked: workspace.course.tab = index
            }
        }
    }

    // 阅读器只在使用时解析 Markdown。实验状态保留在 Course，与页面生命周期解耦。
    Loader {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumWidth: 0
        Layout.minimumHeight: 0
        active: !workspace.course.home
        sourceComponent: [experiment, notes, sources][workspace.course.tab]
    }
    Component { id: experiment; Experiment { course: workspace.course } }
    Component { id: notes; Notes { course: workspace.course } }
    Component { id: sources; Sources { course: workspace.course } }
}
