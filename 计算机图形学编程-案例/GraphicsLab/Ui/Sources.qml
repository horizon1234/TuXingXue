import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import GraphicsLab 1.0

// 在实验、笔记和真实源码之间切换时，不需要离开当前章。
ColumnLayout {
    id: viewer
    required property Course course
    readonly property var files: Reader.sources(course.number)
    readonly property string selected: course.sourceFile || files[0]
    spacing: 12

    RowLayout {
        Label { text: "打开文件"; color: "#536482" }
        OptionField {
            Layout.preferredWidth: 340
            model: viewer.files
            currentIndex: viewer.files.indexOf(viewer.selected)
            displayText: viewer.selected
            onActivated: index => viewer.course.sourceFile = viewer.files[index]
        }
        Item { Layout.fillWidth: true }
        Choice {
            text: "复制代码"
            onClicked: {
                listing.selectAll()
                listing.copy()
                listing.deselect()
            }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: 12
        color: "#111e34"
        ScrollView {
            id: scroll
            anchors.fill: parent
            anchors.margins: 18
            clip: true
            contentWidth: availableWidth
            TextEdit {
                id: listing
                objectName: "listing"
                width: scroll.availableWidth - 14
                text: Reader.source(viewer.selected)
                textFormat: TextEdit.PlainText
                readOnly: true
                selectByMouse: true
                color: "#dae9ff"
                wrapMode: TextEdit.Wrap
                font.family: "Consolas"
                font.pixelSize: 15
                onTextChanged: cursorPosition = 0
            }
        }
    }
}
