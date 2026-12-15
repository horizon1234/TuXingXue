import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 综合应用每一项都可以作为独立的起点，点击名称直达该节。
ColumnLayout {
    id: links
    required property Course course
    required property var chapter
    spacing: 3
    Repeater {
        model: links.visible ? links.chapter.lessons : []
        Button {
            id: lesson
            required property var modelData
            required property int index
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 27
            Layout.maximumHeight: 42
            leftPadding: 9
            text: modelData.name
            objectName: "direct" + links.chapter.number + "-" + index
            background: Rectangle {
                color: lesson.hovered || lesson.visualFocus ? "#dce6ff" : "#f4f7fc"
                radius: 6
            }
            contentItem: Label {
                text: "0" + (lesson.index + 1) + "     " + lesson.text
                color: "#375174"
                font.pixelSize: 13
                verticalAlignment: Text.AlignVCenter
            }
            // 离开目录后本按钮会被销毁，在调用前一次性取出所有参数。
            onClicked: links.course.openLesson(links.chapter.number, index)
        }
    }
    Item { Layout.fillHeight: true; Layout.preferredHeight: 1 }
}
