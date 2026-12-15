import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: catalog
    required property Course course
    spacing: height < 620 ? 10 : 16
    readonly property int count: course.chapters.reduce((n, c) => n + c.lessons.length, 0)

    RowLayout {
        ColumnLayout {
            spacing: 5
            Label { text: "计算机图形学编程"; font.pixelSize: 29; font.bold: true }
            Label { text: "使用 OpenGL 和 C++   ·   第 2 版"; color: "#647592" }
        }
        Item { Layout.fillWidth: true }
        Label { text: catalog.course.chapters.length + " 章笔记    /    " + catalog.count + " 个交互实验"; color: "#536581" }
    }

    // 每页至多两排章节。最后一页还提供通往各实验的快捷入口。
    RowLayout {
        spacing: 10
        Repeater {
            model: ["02 – 07    图形基础", "08 – 13    光影与几何", "14 – 16    综合应用"]
            Choice {
                required property int index
                required property string modelData
                objectName: "group" + index
                text: modelData
                highlighted: catalog.course.group === index
                onClicked: catalog.course.group = index
            }
        }
    }

    // 卡片整体可以进入实验，右下角的独立按钮直达本章笔记。
    GridLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        columns: 3
        columnSpacing: catalog.spacing
        rowSpacing: catalog.spacing
        Repeater {
            model: catalog.course.chapters.slice(catalog.course.group * 6, catalog.course.group * 6 + 6)
            delegate: Rectangle {
                id: card
                required property var modelData
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                Layout.preferredHeight: 1
                radius: 14
                color: "white"
                border.color: hit.hovered || hit.visualFocus ? "#547ffa" : "#dce3ef"

                Button {
                    id: hit
                    anchors.fill: parent
                    objectName: "card" + card.modelData.number
                    Accessible.name: card.modelData.title
                    background: Item {}
                    contentItem: Item {}
                    onClicked: catalog.course.open(card.modelData.number, 0)
                }
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: card.height < 265 ? 5 : 10
                    Cover {
                        Layout.fillHeight: true
                        Layout.fillWidth: true
                        Layout.minimumHeight: 60
                        Layout.maximumHeight: catalog.course.group === 2 ? 230 : 400
                        chapter: card.modelData.number
                    }
                    RowLayout {
                        Layout.topMargin: 3
                        Layout.leftMargin: 5
                        spacing: 10
                        Label {
                            text: String(card.modelData.number).padStart(2, "0")
                            font.bold: true
                            color: "#335be6"
                            font.pixelSize: 17
                        }
                        Label {
                            text: card.modelData.title
                            font.bold: true
                            font.pixelSize: card.modelData.title.length > 9 ? 16 : 18
                        }
                    }
                    Label {
                        visible: card.height >= 250
                        Layout.leftMargin: 5
                        text: card.modelData.topic
                        color: "#60718c"
                    }
                    LessonLinks {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        visible: catalog.course.group === 2
                        chapter: card.modelData
                        course: catalog.course
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 5
                        Label {
                            Layout.fillWidth: true
                            text: card.modelData.lessons.length + " 个实验   →"
                            color: "#305ae6"
                            font.bold: true
                        }
                        Button {
                            id: notes
                            objectName: "notes" + card.modelData.number
                            text: "精华笔记"
                            implicitHeight: 32
                            implicitWidth: 82
                            background: Rectangle {
                                radius: 6
                                color: notes.hovered || notes.visualFocus ? "#dee8ff" : "#f1f5fb"
                            }
                            contentItem: Label {
                                text: notes.text
                                color: "#3d5271"
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: catalog.course.open(card.modelData.number, 1)
                        }
                    }
                }
            }
        }
    }
}
