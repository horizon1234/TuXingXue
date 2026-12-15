import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import RasterLab.Canvas 1.0

ApplicationWindow {
    id: root
    width: 1280
    height: 820
    minimumWidth: 1100
    minimumHeight: 720
    visible: true
    title: qsTr("第 6–8 章 · 二维光栅化实验室")
    color: "#edf1f7"
    font.family: "Microsoft YaHei"
    font.pixelSize: 13
    palette.highlight: "#4166e9"
    palette.button: "#f2f5fa"
    palette.buttonText: "#243552"
    palette.windowText: "#243552"

    component SmallTitle: Label {
        font.pixelSize: 13
        font.bold: true
        color: "#20314f"
    }

    component LabButton: Button {
        id: button
        implicitHeight: 34
        implicitWidth: Math.max(74, contentItem.implicitWidth + 24)
        contentItem: Label {
            text: button.text
            color: button.highlighted ? "white" : "#304466"
            font: button.font
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 5
            color: button.highlighted ? (button.down ? "#3153cd" : "#4166e9")
                                      : (button.down ? "#e1e8f5" : button.hovered ? "#e8eef9" : "#f1f4fa")
            opacity: button.enabled ? 1 : 0.45
        }
        opacity: enabled ? 1 : 0.5
    }

    header: Rectangle {
        color: "white"
        implicitHeight: 150
        ColumnLayout {
            anchors.fill: parent
            anchors.leftMargin: 24
            anchors.rightMargin: 24
            anchors.topMargin: 14
            anchors.bottomMargin: 12
            spacing: 10
            RowLayout {
                Layout.fillWidth: true
                ColumnLayout {
                    spacing: 2
                    Label { text: "二维光栅化实验室"; font.pixelSize: 23; font.bold: true; color: "#172744" }
                    Label { text: "从一个像素，到一个三角形"; color: "#7a879e"; font.pixelSize: 12 }
                }
                Item { Layout.fillWidth: true }
                Label { text: "第 6–8 章  /  CPU 软件绘制"; color: "#64748b" }
                Rectangle {
                    width: 100; height: 30; radius: 15; color: "#edf2ff"
                    Label { anchors.centerIn: parent; text: "128 × 128"; color: "#4166e9"; font.bold: true }
                }
            }
            RowLayout {
                spacing: 8
                Repeater {
                    model: ["06  直线", "07  填充三角形", "08  着色三角形"]
                    delegate: LabButton {
                        required property int index
                        required property string modelData
                        text: modelData
                        Layout.preferredWidth: 170
                        Layout.preferredHeight: 34
                        highlighted: lab.mode === index
                        onClicked: lab.mode = index
                    }
                }
                Item { Layout.fillWidth: true }
                ComboBox {
                    id: presets
                    Layout.preferredWidth: 160
                    Layout.preferredHeight: 34
                    model: lab.presetNames
                    onActivated: lab.applyPreset(currentIndex)
                }
                LabButton {
                    text: "重置顶点"; Layout.preferredHeight: 34
                    onClicked: { lab.resetScene(); presets.currentIndex = 0 }
                }
            }
            Label {
                Layout.fillWidth: true
                text: lab.lesson
                color: lab.degenerate ? "#a66b08" : "#64748b"
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                maximumLineCount: 2
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 16
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 10
            color: "white"
            border.color: "#e0e6f0"
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 1
                spacing: 0
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 46
                    Layout.leftMargin: 16
                    Layout.rightMargin: 12
                    spacing: 8
                    SmallTitle { text: "像素画布" }
                    Label { text: "拖动圆点，改变顶点"; color: "#8491a7"; font.pixelSize: 12 }
                    Item { Layout.fillWidth: true }
                    CheckBox {
                        text: "网格"; checked: true
                        onToggled: canvas.showGrid = checked
                    }
                    Label { text: canvas.zoom.toFixed(1) + "×"; color: "#64748b"; Layout.preferredWidth: 32 }
                    Slider {
                        Layout.preferredWidth: 100
                        from: 1; to: 6; value: canvas.zoom
                        onMoved: canvas.zoom = value
                    }
                    ToolButton { text: "适应"; onClicked: canvas.resetView() }
                }
                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    RasterCanvas {
                        id: canvas
                        objectName: "pixelCanvas"
                        controller: lab
                        anchors.fill: parent
                    }
                    Rectangle {
                        anchors.left: parent.left
                        anchors.top: parent.top
                        anchors.margins: 12
                        width: 150; height: 196
                        color: "#faffffff"; radius: 7
                        border.color: "#dce3ee"
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 12; spacing: 6
                            SmallTitle { text: "像素放大镜"; font.pixelSize: 12 }
                            RasterCanvas {
                                controller: lab
                                detailView: true
                                focusX: canvas.hoverValid ? canvas.hoverX : lab.selectedX
                                focusY: canvas.hoverValid ? canvas.hoverY : lab.selectedY
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                            }
                            Label { text: "13 × 13 · 橙框为中心像素"; font.pixelSize: 10; color: "#8491a7" }
                            Label {
                                text: "中心 (" + (canvas.hoverValid ? canvas.hoverX : lab.selectedX)
                                      + ", " + (canvas.hoverValid ? canvas.hoverY : lab.selectedY) + ")"
                                font.pixelSize: 11; color: "#64748b"
                            }
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 38
                    Layout.leftMargin: 14
                    Layout.rightMargin: 14
                    Label { text: canvas.pixelInfo; color: "#64748b"; font.pixelSize: 11 }
                    Item { Layout.fillWidth: true }
                    Label { text: "滚轮缩放 · 右键平移"; color: "#8491a7"; font.pixelSize: 11 }
                }
            }
        }

        ScrollView {
            id: inspector
            Layout.preferredWidth: 304
            Layout.fillHeight: true
            clip: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ColumnLayout {
                width: inspector.availableWidth
                spacing: 12
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: vertexControls.implicitHeight + 28
                    radius: 10; color: "white"; border.color: "#e0e6f0"
                    ColumnLayout {
                        id: vertexControls
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                        anchors.margins: 14
                        spacing: 8
                        RowLayout {
                            SmallTitle { text: "顶点与属性" }
                            Item { Layout.fillWidth: true }
                            Label { text: "整数像素坐标"; font.pixelSize: 11; color: "#8491a7" }
                        }
                        ButtonGroup { id: vertexGroup }
                        Repeater {
                            model: lab.vertices
                            delegate: RadioButton {
                                required property int index
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 28
                                ButtonGroup.group: vertexGroup
                                checked: lab.selectedVertex === index
                                text: modelData.label + "    (" + modelData.x + ", " + modelData.y + ")"
                                      + (lab.mode === 2 ? "    h=" + modelData.intensity.toFixed(2) : "")
                                font.pixelSize: 12
                                onClicked: lab.selectedVertex = index
                            }
                        }
                        Rectangle { Layout.fillWidth: true; height: 1; color: "#edf1f7" }
                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: "X"; color: "#4166e9"; font.bold: true }
                            SpinBox {
                                objectName: "vertexX"
                                Layout.fillWidth: true; Layout.preferredHeight: 32
                                from: -64; to: 63; editable: true; value: lab.selectedX
                                onValueModified: lab.selectedX = value
                            }
                            Label { text: "Y"; color: "#169b86"; font.bold: true }
                            SpinBox {
                                objectName: "vertexY"
                                Layout.fillWidth: true; Layout.preferredHeight: 32
                                from: -64; to: 63; editable: true; value: lab.selectedY
                                onValueModified: lab.selectedY = value
                            }
                        }
                        RowLayout {
                            visible: lab.mode === 2
                            Label { text: "强度 h"; font.pixelSize: 12; color: "#64748b" }
                            Slider {
                                objectName: "intensitySlider"
                                Layout.fillWidth: true
                                from: 0; to: 1; stepSize: 0.01; value: lab.selectedIntensity
                                onMoved: lab.selectedIntensity = value
                            }
                            Label { text: lab.selectedIntensity.toFixed(2); color: "#169b86" }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: lab.mode === 2 ? "h=0 为黑色，h=1 为原始基色。" : "选中圆点后，可用方向键微调。"
                            font.pixelSize: 11; color: "#8491a7"; wrapMode: Text.WordWrap
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: stepControls.implicitHeight + 28
                    radius: 10; color: "white"; border.color: "#e0e6f0"
                    ColumnLayout {
                        id: stepControls
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                        anchors.margins: 14
                        spacing: 9
                        RowLayout {
                            SmallTitle { text: "当前步骤" }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: lab.visibleSteps === lab.totalSteps ? "绘制完成" : lab.visibleSteps === 0 ? "尚未绘制" : "绘制中"
                                color: "#169b86"; font.pixelSize: 11
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: lab.stepDescription
                            wrapMode: Text.WordWrap
                            lineHeight: 1.25
                            color: "#64748b"
                            font.pixelSize: 12
                        }
                        Label {
                            text: lab.visiblePixels + " / " + lab.totalPixels + "  像素"
                            color: "#4166e9"; font.bold: true
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: 4
                    Layout.rightMargin: 4
                    text: "移动指针检查像素；移出画布时，放大镜跟随选中顶点。\n\n虚线为几何参考边界，圆点为交互标记。彩色像素由 C++ 计算。"
                    color: "#8491a7"; font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    footer: Rectangle {
        implicitHeight: 106
        color: "white"
        Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: "#e0e6f0" }
        ColumnLayout {
            anchors.fill: parent
            anchors.leftMargin: 24; anchors.rightMargin: 24
            anchors.topMargin: 10; anchors.bottomMargin: 12
            spacing: 6
            RowLayout {
                Layout.fillWidth: true
                SmallTitle { text: lab.mode === 0 || lab.degenerate ? "像素步进" : "扫描线步进"; Layout.preferredWidth: 84 }
                Slider {
                    id: stepSlider
                    objectName: "stepSlider"
                    Layout.fillWidth: true
                    from: 0; to: lab.totalSteps; stepSize: 1
                    value: lab.visibleSteps
                    onMoved: { lab.pause(); lab.visibleSteps = Math.round(value) }
                }
                Label {
                    text: lab.visibleSteps + " / " + lab.totalSteps
                    Layout.preferredWidth: 80; horizontalAlignment: Text.AlignRight
                    color: "#64748b"; font.bold: true
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                LabButton { objectName: "rewindButton"; text: "回到起点"; onClicked: lab.rewind() }
                LabButton { objectName: "backButton"; text: "上一步"; enabled: lab.visibleSteps > 0; onClicked: lab.stepBack() }
                LabButton {
                    objectName: "playButton"
                    text: lab.playing ? "暂停" : "播放过程"
                    highlighted: true
                    Layout.preferredWidth: 112
                    onClicked: lab.togglePlayback()
                }
                LabButton { objectName: "nextButton"; text: "下一步"; enabled: lab.visibleSteps < lab.totalSteps; onClicked: lab.stepForward() }
                LabButton { objectName: "completeButton"; text: "显示全部"; onClicked: lab.showAll() }
                Item { Layout.fillWidth: true }
                Label { text: "播放速度"; font.pixelSize: 12; color: "#8491a7" }
                ComboBox {
                    Layout.preferredWidth: 110
                    model: ["慢速", "标准", "快速"]
                    currentIndex: 1
                    onActivated: lab.playbackInterval = [240, 90, 25][currentIndex]
                }
                Label { text: "每步 " + lab.playbackInterval + " ms"; font.pixelSize: 11; color: "#8491a7" }
            }
        }
    }
}
