import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PipelineLab 1.0

ApplicationWindow {
    id: root
    width: 1120
    height: 700
    minimumWidth: 920
    minimumHeight: 640
    visible: true
    title: "第 2 章 · OpenGL 图像管线"
    color: "#10181e"
    font.family: Qt.platform.os === "windows" ? "Microsoft YaHei UI" : "Inter"
    font.pixelSize: 14
    palette.highlight: "#75dfc9"

    readonly property color panel: "#17232b"
    readonly property color borderColor: "#2c3b45"
    readonly property color foreground: "#eff5f7"
    readonly property color secondary: "#afc0c8"
    readonly property color accent: "#75dfc9"

    property int stage: PipelineView.Triangle
    property bool playing: true
    readonly property real offsetLimit: 0.55
    readonly property real travel: 2 * offsetLimit
    property real phase: offsetLimit
    readonly property real offset: phase < travel ? phase - offsetLimit
                                                  : travel + offsetLimit - phase

    readonly property var lessons: [
        {
            name: "红色清屏", section: "程序 2.1", heading: "清空颜色缓冲区",
            description: "glClearColor 指定颜色，glClear 把它写入颜色缓冲区。这个场景只需要两次 OpenGL 调用。",
            code: "glClearColor(1.0, 0.0, 0.0, 1.0);\nglClear(GL_COLOR_BUFFER_BIT);",
            observation: "画布上的每个像素都被清为红色。"
        }, {
            name: "中心点", section: "程序 2.2–2.4", heading: "画出第一个点",
            description: "顶点着色器写入 gl_Position 和 gl_PointSize，光栅化产生片段，片段着色器为每个片段输出颜色。",
            code: "// point.vert\ngl_Position = vec4(0.0, 0.0, 0.0, 1.0);\ngl_PointSize = pointSize;\n\n// C++\nglDrawArrays(GL_POINTS, 0, 1);",
            observation: "点位于画布中心，边长为 30 个帧缓冲像素。"
        }, {
            name: "片段着色", section: "扩展 · 片段坐标", heading: "按像素位置着色",
            description: "同一个中心顶点生成许多片段。片段着色器读取 gl_FragCoord.x，每 12 个像素切换一次颜色。",
            code: "// pattern.frag\nfloat x = gl_FragCoord.x;\nfloat stripe = mod(floor(x / 12.0), 2.0);\nfragColor = vec4(mix(a, b, stripe), 1.0);",
            observation: "放大的点内部出现两色竖条纹。"
        }, {
            name: "三角形", section: "程序 2.5", heading: "用 gl_VertexID 选取顶点",
            description: "顶点着色器用 gl_VertexID 读取三个预设坐标。GL_TRIANGLES 将这三个顶点组装成一个三角形。",
            code: "// triangle.vert\nvec2 p = vertices[gl_VertexID];\ngl_Position = vec4(p, 0.0, 1.0);\n\n// C++\nglDrawArrays(GL_TRIANGLES, 0, 3);",
            observation: "三个顶点围成区域，片段着色器为内部填色。"
        }, {
            name: "水平动画", section: "程序 2.6", heading: "用 uniform 移动图元",
            description: "C++ 每帧上传 offset。顶点着色器把它加到三个顶点的 x 坐标上，三角形整体沿水平方向移动。",
            code: "// C++\nprogram.setUniformValue(\"offset\", x);\n\n// triangle.vert\nvec2 p = vertices[gl_VertexID];\ngl_Position = vec4(p.x + offset, p.y,\n                   0.0, 1.0);",
            observation: "暂停后调整偏移量，观察三角形平移。"
        }
    ]
    readonly property var lesson: lessons[stage]

    FrameAnimation {
        running: root.visible && root.stage === PipelineView.Animation && root.playing
        onTriggered: root.phase = (root.phase + frameTime * 0.65) % (2 * root.travel)
    }

    component ActionButton: Button {
        id: control
        implicitHeight: 39
        font.pixelSize: 14
        contentItem: Text {
            text: control.text
            font: control.font
            color: control.highlighted ? "#0e2525" : root.foreground
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            color: control.highlighted ? (control.down ? "#49c8b2" : root.accent)
                                       : (control.down || control.hovered ? "#273841" : root.panel)
            radius: 5
            border.color: control.activeFocus ? "white" : (control.highlighted ? root.accent : root.borderColor)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 15

        ColumnLayout {
            spacing: 5
            Label {
                text: "计算机图形学编程  /  第 2 章"
                font.pixelSize: 13
                color: root.accent
            }
            Label {
                text: "OpenGL 图像管线"
                font.pixelSize: 29
                font.bold: true
                color: root.foreground
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: root.lessons
                delegate: ActionButton {
                    required property int index
                    required property var modelData
                    objectName: "stage" + index
                    Layout.fillWidth: true
                    text: modelData.name
                    highlighted: root.stage === index
                    onClicked: root.stage = index
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 15

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: root.panel
                border.color: root.borderColor
                radius: 8

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 9

                    Label {
                        text: "渲染画布"
                        color: root.foreground
                        font.bold: true
                    }
                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        PipelineView {
                            id: viewport
                            objectName: "viewport"
                            anchors.fill: parent
                            stage: root.stage
                            offset: root.stage === PipelineView.Animation ? root.offset : 0
                        }
                        Rectangle {
                            anchors.fill: parent
                            visible: viewport.errorString.length > 0
                            color: "#251b1b"
                            Label {
                                anchors.fill: parent
                                anchors.margins: 16
                                text: viewport.errorString
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                                color: "#ffb4a8"
                            }
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        text: viewport.graphicsInfo
                        color: root.secondary
                        font.pixelSize: 12
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 366
                Layout.fillHeight: true
                color: root.panel
                border.color: root.borderColor
                radius: 8

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 17
                    spacing: 12

                    Label {
                        text: root.lesson.section
                        color: root.accent
                        font.pixelSize: 12
                    }
                    Label {
                        Layout.fillWidth: true
                        text: root.lesson.heading
                        color: root.foreground
                        font.pixelSize: 18
                        font.bold: true
                    }
                    Label {
                        Layout.fillWidth: true
                        text: root.lesson.description
                        wrapMode: Text.Wrap
                        color: root.secondary
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: snippet.implicitHeight + 24
                        radius: 5
                        color: "#0e171d"
                        Label {
                            id: snippet
                            anchors.fill: parent
                            anchors.margins: 12
                            text: root.lesson.code
                            textFormat: Text.PlainText
                            font.family: Qt.platform.os === "windows" ? "Consolas" : "Courier Prime"
                            font.pixelSize: 12
                            color: "#d3e6ea"
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        visible: root.stage === PipelineView.Animation
                        spacing: 5

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: "offset  " + root.offset.toFixed(2)
                                color: root.foreground
                            }
                            ActionButton {
                                objectName: "playPause"
                                text: root.playing ? "暂停" : "播放"
                                onClicked: root.playing = !root.playing
                            }
                        }
                        Slider {
                            objectName: "offsetSlider"
                            Layout.fillWidth: true
                            from: -root.offsetLimit
                            to: root.offsetLimit
                            value: root.offset
                            Accessible.name: "水平偏移"
                            onPressedChanged: {
                                if (pressed)
                                    root.playing = false
                            }
                            onMoved: {
                                root.playing = false
                                root.phase = value + root.offsetLimit
                            }
                        }
                    }
                    Item { Layout.fillHeight: true }
                    Label {
                        Layout.fillWidth: true
                        text: root.lesson.observation
                        wrapMode: Text.Wrap
                        color: root.secondary
                    }
                }
            }
        }
    }
}
