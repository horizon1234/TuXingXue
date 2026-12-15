import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 窄屏折叠为章号，给中间的 OpenGL 画布留出空间。
Rectangle {
    id: bar
    required property Course course
    required property bool compact
    implicitWidth: compact ? 76 : 232
    readonly property bool condensed: height < 740
    color: "#111e39"

    component Entry: Button {
        id: entry
        required property string number
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredHeight: 40
        Layout.minimumHeight: 25
        Layout.maximumHeight: 48
        leftPadding: 0
        rightPadding: 0
        background: Rectangle {
            radius: 8
            color: entry.highlighted ? "#325eef" : entry.hovered ? "#203457" : "transparent"
            border.color: entry.visualFocus ? "white" : "transparent"
        }
        contentItem: RowLayout {
            spacing: 0
            Label {
                Layout.preferredWidth: 46
                horizontalAlignment: Text.AlignHCenter
                text: entry.number
                color: entry.highlighted ? "white" : "#a0b4db"
                font.pixelSize: 15
                font.bold: true
                // 目录图标用四个小格组成，在没有特殊符号字体的设备上也能显示。
                Grid {
                    anchors.centerIn: parent
                    visible: entry.number.length === 0
                    columns: 2
                    spacing: 3
                    Repeater {
                        model: 4
                        Rectangle {
                            width: 6
                            height: 6
                            radius: 1
                            color: entry.highlighted ? "white" : "#a0b4db"
                        }
                    }
                }
            }
            Label {
                visible: !bar.compact
                Layout.fillWidth: true
                text: entry.text
                font.pixelSize: entry.text.length > 9 ? 13 : 14
                color: entry.highlighted ? "white" : "#dbe5f6"
                font.bold: entry.highlighted
            }
        }
        ToolTip.visible: bar.compact && hovered
        ToolTip.text: text
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: bar.condensed ? 2 : 4
        RowLayout {
            Layout.topMargin: bar.condensed ? 0 : 8
            Layout.bottomMargin: bar.condensed ? 6 : 15
            Layout.alignment: Qt.AlignHCenter
            spacing: 10
            Image { source: "Logo.svg"; sourceSize.width: 33; sourceSize.height: 35 }
            Label {
                visible: !bar.compact
                text: "图形学实验室"
                font.pixelSize: 20
                font.bold: true
                color: "white"
            }
        }
        Entry {
            objectName: "home"
            number: ""
            text: "章节目录"
            highlighted: bar.course.home
            onClicked: bar.course.home = true
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: bar.condensed ? 4 : 7
            Layout.bottomMargin: bar.condensed ? 4 : 7
            implicitHeight: 1
            color: "#293957"
        }
        Repeater {
            model: bar.course.chapters
            delegate: Entry {
                required property var modelData
                objectName: "chapter" + modelData.number
                number: String(modelData.number).padStart(2, "0")
                text: modelData.title
                highlighted: !bar.course.home && bar.course.number === modelData.number
                onClicked: bar.course.open(modelData.number, 0)
            }
        }
        Item { Layout.fillHeight: true; Layout.preferredHeight: 1 }
        Label {
            visible: !bar.compact && !bar.condensed
            Layout.leftMargin: 12
            Layout.bottomMargin: 2
            text: "OpenGL    /    C++    /    Qt 6"
            color: "#98abc9"
            font.pixelSize: 12
        }
    }
}
