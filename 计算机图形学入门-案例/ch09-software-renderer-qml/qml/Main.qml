import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    property bool advancedControls: false
    property bool showDiagnostic: false
    width: 1320; height: 850
    minimumWidth: 1100; minimumHeight: 740
    visible: true
    title: lab.extended ? "第 15 章 · 光栅化效果实验室" : "第 9–14 章 · 软件渲染实验室"
    color: "#edf1f7"
    font.family: "Microsoft YaHei"; font.pixelSize: 13
    palette.highlight: "#4166e9"
    palette.buttonText: "#304466"; palette.windowText: "#243552"

    component Heading: Label { font.bold: true; color: "#20314f" }
    component LabButton: Button {
        id: control
        implicitHeight: 34; implicitWidth: Math.max(70, contentItem.implicitWidth + 22)
        contentItem: Label {
            text: control.text; font: control.font
            color: control.highlighted ? "white" : "#304466"
            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 5
            color: control.highlighted ? (control.down ? "#3153cd" : "#4166e9")
                    : control.down ? "#dce5f5" : control.hovered ? "#e8eef9" : "#f1f4fa"
        }
    }
    component Parameter: RowLayout {
        id: parameter
        property string label
        property real number: 0
        property real lower: 0
        property real upper: 1
        property real increment: 0
        property int digits: 1
        signal edited(real number)
        spacing: 7
        Label { text: parameter.label; color: "#64748b"; font.pixelSize: 12; Layout.preferredWidth: 64 }
        Slider {
            from: parameter.lower; to: parameter.upper; value: parameter.number; stepSize: parameter.increment
            Layout.fillWidth: true
            onMoved: { lab.animating = false; parameter.edited(value) }
        }
        Label { text: parameter.number.toFixed(parameter.digits); color: "#4166e9"; font.pixelSize: 11; horizontalAlignment: Text.AlignRight; Layout.preferredWidth: 44 }
    }
    header: Rectangle {
        implicitHeight: 152; color: "white"
        ColumnLayout {
            anchors.fill: parent; anchors.leftMargin: 22; anchors.rightMargin: 22; anchors.topMargin: 13; anchors.bottomMargin: 10; spacing: 9
            RowLayout {
                ColumnLayout {
                    spacing: 1
                    Label { text: lab.extended ? "光栅化效果实验室" : "软件渲染实验室"; font.pixelSize: 23; font.bold: true; color: "#172744" }
                    Label { text: lab.extended ? "从表面细节，到环境与阴影" : "从三维顶点，到屏幕像素"; font.pixelSize: 12; color: "#8491a7" }
                }
                Item { Layout.fillWidth: true }
                Label { text: "C++ CPU 光栅化"; color: "#64748b" }
                Rectangle {
                    width: 136; height: 30; radius: 15; color: "#edf2ff"
                    Label { anchors.centerIn: parent; text: lab.milliseconds.toFixed(1) + " ms / 帧"; color: "#4166e9"; font.bold: true }
                }
            }
            RowLayout {
                spacing: 7
                Repeater {
                    model: lab.stageNames
                    delegate: LabButton {
                        required property int index
                        required property string modelData
                        text: modelData; highlighted: lab.stage === index
                        Layout.preferredWidth: lab.extended ? 174 : 139
                        onClicked: { lab.animating = false; lab.stage = index }
                    }
                }
                Item { Layout.fillWidth: true }
                LabButton { text: "重置本章"; onClicked: lab.reset() }
            }
            Label {
                text: lab.lesson; Layout.fillWidth: true; font.pixelSize: 12; color: "#64748b"
                wrapMode: Text.WordWrap; maximumLineCount: 2
            }
        }
    }
    RowLayout {
        anchors.fill: parent; anchors.margins: 17; spacing: 15
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true
            color: "white"; radius: 10; border.color: "#dfe6f1"
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 1; spacing: 0
                RowLayout {
                    Layout.fillWidth: true; Layout.preferredHeight: 46; Layout.leftMargin: 14; Layout.rightMargin: 12; spacing: 8
                    Heading { text: root.showDiagnostic ? lab.diagnosticTitle : "相机画布" }
                    Label {
                        text: root.showDiagnostic ? "点击缩略图返回相机画布" : "左键拖动旋转模型 · 右键环绕相机"
                        font.pixelSize: 11; color: "#8491a7"
                        Layout.fillWidth: true; elide: Text.ElideRight
                    }
                    LabButton { text: root.showDiagnostic ? "返回相机" : "观察中间图"; highlighted: root.showDiagnostic; onClicked: root.showDiagnostic = !root.showDiagnostic }
                    LabButton { text: lab.animating ? "停止旋转" : "自动旋转"; highlighted: lab.animating; onClicked: lab.animating = !lab.animating }
                    ComboBox {
                        Layout.preferredWidth: 128; Layout.preferredHeight: 32
                        model: ["240 × 240", "360 × 360", "480 × 480"]
                        currentIndex: lab.resolution === 240 ? 0 : lab.resolution === 480 ? 2 : 1
                        onActivated: lab.resolution = [240,360,480][currentIndex]
                    }
                }
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true; color: "#e9eef6"; clip: true
                    Image {
                        id: frame
                        objectName: "renderedFrame"
                        anchors.centerIn: parent
                        width: Math.max(1, Math.min(parent.width - 24, parent.height - 24)); height: width
                        source: "image://software/" + (root.showDiagnostic ? "diagnostic" : "frame") + "?revision=" + lab.revision
                        cache: false; smooth: false; fillMode: Image.PreserveAspectFit
                        MouseArea {
                            enabled: !root.showDiagnostic
                            anchors.fill: parent; hoverEnabled: true
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            property real lastX: 0
                            property real lastY: 0
                            onPressed: function(mouse) { lab.animating = false; lastX = mouse.x; lastY = mouse.y }
                            onPositionChanged: function(mouse) {
                                if(mouse.buttons & Qt.LeftButton) lab.angle = lab.angle + (mouse.x - lastX) * 0.5
                                else if(mouse.buttons & Qt.RightButton) lab.orbit((mouse.x - lastX) * 0.4, (mouse.y - lastY) * 0.3)
                                lastX = mouse.x; lastY = mouse.y
                                lab.inspectPixel(Math.floor(mouse.x / width * lab.resolution), Math.floor(mouse.y / height * lab.resolution))
                            }
                            onWheel: function(wheel) { lab.distance = lab.distance - wheel.angleDelta.y / 120 * 0.5; wheel.accepted = true }
                        }
                    }
                    Rectangle {
                        anchors.left: parent.left; anchors.top: parent.top; anchors.margins: 10
                        width: 164; height: 170; radius: 7
                        color: "#faffffff"; border.color: "#dce3ee"
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 10; spacing: 7
                            Heading { text: root.showDiagnostic ? "相机图像" : lab.diagnosticTitle; font.pixelSize: 11; Layout.fillWidth: true; wrapMode: Text.WordWrap }
                            Image {
                                Layout.fillWidth: true; Layout.fillHeight: true; fillMode: Image.PreserveAspectFit
                                source: "image://software/" + (root.showDiagnostic ? "frame" : "diagnostic") + "?revision=" + lab.revision
                                cache: false; smooth: false
                            }
                            Label { text: "点击切换到主画布"; color: "#8491a7"; font.pixelSize: 10 }
                        }
                        MouseArea { anchors.fill: parent; onClicked: root.showDiagnostic = !root.showDiagnostic }
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true; Layout.leftMargin: 14; Layout.rightMargin: 14
                    Layout.topMargin: 8; Layout.bottomMargin: 8; spacing: 4
                    Label { text: lab.pixelText; font.pixelSize: 11; color: "#64748b"; Layout.fillWidth: true; elide: Text.ElideRight }
                    Label { text: lab.summary; font.pixelSize: 11; color: "#8491a7"; Layout.fillWidth: true; wrapMode: Text.WordWrap; maximumLineCount: 4 }
                }
            }
        }
        ScrollView {
            id: inspector
            Layout.preferredWidth: 310; Layout.fillHeight: true
            clip: true; contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ColumnLayout {
                width: inspector.availableWidth; spacing: 12
                Rectangle {
                    Layout.fillWidth: true; implicitHeight: geometryControls.implicitHeight + 26
                    radius: 10; color: "white"; border.color: "#dfe6f1"
                    ColumnLayout {
                        id: geometryControls
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 13; spacing: 4
                        Heading { text: "场景与变换" }
                        ComboBox {
                            Layout.fillWidth: true; Layout.preferredHeight: 32
                            model: ["多物体场景", "交叠图元 · 深度", "穿越近面 · 裁剪", "棋盘远景 · 纹理"]
                            currentIndex: lab.preset; onActivated: lab.preset = currentIndex
                        }
                        Parameter { Layout.fillWidth: true; label: "模型旋转"; number: lab.angle; lower: -180; upper: 180; digits: 0; onEdited: function(v) { lab.angle = v } }
                        Parameter { visible: root.advancedControls || (!lab.extended && lab.stage === 1); Layout.fillWidth: true; label: "模型平移 X"; number: lab.modelX; lower: -4; upper: 4; onEdited: function(v) { lab.modelX = v } }
                        Parameter { visible: root.advancedControls || (!lab.extended && (lab.stage === 1 || lab.stage === 2)); Layout.fillWidth: true; label: "模型平移 Z"; number: lab.modelZ; lower: -5; upper: 5; onEdited: function(v) { lab.modelZ = v } }
                        Parameter { visible: root.advancedControls || (!lab.extended && lab.stage === 1); Layout.fillWidth: true; label: "模型缩放"; number: lab.modelScale; lower: 0.3; upper: 2; onEdited: function(v) { lab.modelScale = v } }
                        Parameter { visible: root.advancedControls || (!lab.extended && lab.stage === 1); Layout.fillWidth: true; label: "相机方位"; number: lab.yaw; lower: -180; upper: 180; digits: 0; onEdited: function(v) { lab.yaw = v } }
                        Parameter { visible: root.advancedControls || (!lab.extended && lab.stage === 1); Layout.fillWidth: true; label: "相机俯仰"; number: lab.elevation; lower: -45; upper: 75; digits: 0; onEdited: function(v) { lab.elevation = v } }
                        Parameter { Layout.fillWidth: true; label: "相机距离"; number: lab.distance; lower: 2; upper: 18; onEdited: function(v) { lab.distance = v } }
                        Parameter { visible: !lab.orthographic; Layout.fillWidth: true; label: "投影距离 d"; number: lab.projection; lower: 0.45; upper: 2.5; digits: 2; onEdited: function(v) { lab.projection = v } }
                        Parameter { visible: lab.orthographic; Layout.fillWidth: true; label: "正交高度"; number: lab.orthoSize; lower: 4; upper: 24; onEdited: function(v) { lab.orthoSize = v } }
                        Parameter { visible: root.advancedControls || (!lab.extended && lab.stage === 2); Layout.fillWidth: true; label: "近面距离"; number: lab.nearPlane; lower: 0.1; upper: 4; digits: 2; onEdited: function(v) { lab.nearPlane = v } }
                        CheckBox { text: "展开全部变换参数"; checked: root.advancedControls; onToggled: root.advancedControls = checked }
                    }
                }
                Rectangle {
                    Layout.fillWidth: true; implicitHeight: renderControls.implicitHeight + 26
                    radius: 10; color: "white"; border.color: "#dfe6f1"
                    ColumnLayout {
                        id: renderControls
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 13; spacing: 3
                        Heading { text: lab.extended ? "效果参数" : "算法对照" }
                        RowLayout {
                            visible: !lab.extended
                            CheckBox { text: "裁剪"; checked: lab.clipping; onToggled: lab.clipping = checked }
                            CheckBox { text: "深度测试"; checked: lab.depthTest; onToggled: lab.depthTest = checked }
                        }
                        CheckBox { visible: !lab.extended && (lab.stage === 0 || root.advancedControls); text: "正交投影对照"; checked: lab.orthographic; onToggled: lab.orthographic = checked }
                        RowLayout {
                            visible: !lab.extended
                            CheckBox { text: "背面剔除"; checked: lab.culling; onToggled: lab.culling = checked }
                            CheckBox { text: "反转顺序"; checked: lab.reverseOrder; onToggled: lab.reverseOrder = checked }
                        }
                        ComboBox {
                            visible: !lab.extended && lab.stage === 4
                            Layout.fillWidth: true; Layout.preferredHeight: 32
                            model: ["Flat · 每面光照", "Gouraud · 顶点光照", "Phong · 逐像素光照"]
                            currentIndex: lab.shading; onActivated: lab.shading = currentIndex
                        }
                        CheckBox {
                            visible: !lab.extended && lab.stage === 5
                            text: "透视校正 UV"; checked: lab.perspectiveCorrect; onToggled: lab.perspectiveCorrect = checked
                        }
                        ComboBox {
                            visible: !lab.extended && lab.stage === 5
                            Layout.fillWidth: true; Layout.preferredHeight: 32
                            model: ["最近邻", "双线性", "Mipmap · 逐级选择", "三线性 · 层间融合"]
                            currentIndex: lab.filter; onActivated: lab.filter = currentIndex
                        }
                        CheckBox { visible: lab.extended; text: "启用当前效果"; checked: lab.effectEnabled; onToggled: lab.effectEnabled = checked }
                        Parameter { visible: lab.extended && lab.stage < 2; Layout.fillWidth: true; label: "效果强度"; number: lab.strength; lower: 0; upper: 2; onEdited: function(v) { lab.strength = v } }
                        Parameter { visible: lab.extended || lab.stage >= 3; Layout.fillWidth: true; label: "光源 X"; number: lab.lightX; lower: -8; upper: 8; onEdited: function(v) { lab.lightX = v } }
                        Parameter { visible: lab.extended || lab.stage >= 3; Layout.fillWidth: true; label: "光源高度"; number: lab.lightY; lower: 1; upper: 10; onEdited: function(v) { lab.lightY = v } }
                        CheckBox { visible: lab.extended && lab.stage === 3; text: "PCF 可见性过滤"; checked: lab.pcf; onToggled: lab.pcf = checked }
                        Parameter { visible: lab.extended && lab.stage === 3; Layout.fillWidth: true; label: "阴影 bias"; number: lab.bias; lower: 0; upper: 0.2; digits: 3; onEdited: function(v) { lab.bias = v } }
                    }
                }
                Rectangle {
                    Layout.fillWidth: true; implicitHeight: 218
                    radius: 10; color: "white"; border.color: "#dfe6f1"
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 13; spacing: 8
                        Heading { text: lab.diagnosticTitle; font.pixelSize: 12 }
                        Image {
                            Layout.fillWidth: true; Layout.fillHeight: true
                            source: "image://software/diagnostic?revision=" + lab.revision
                            cache: false; smooth: false; fillMode: Image.PreserveAspectFit
                        }
                    }
                }
                Rectangle {
                    Layout.fillWidth: true; implicitHeight: matrixColumn.implicitHeight + 26
                    radius: 10; color: "white"; border.color: "#dfe6f1"
                    ColumnLayout {
                        id: matrixColumn
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 13; spacing: 9
                        Heading { text: "物体 1 的模型矩阵"; font.pixelSize: 12 }
                        Label { text: lab.matrixText; font.family: "Consolas"; font.pixelSize: 10; color: "#64748b" }
                        Label { Layout.fillWidth: true; text: "位置使用 w=1，方向使用 w=0。相机朝 +Z，投影前先完成裁剪。"; font.pixelSize: 11; color: "#8491a7"; wrapMode: Text.WordWrap }
                    }
                }
            }
        }
    }
    footer: Rectangle {
        implicitHeight: 43; color: "white"
        RowLayout {
            anchors.fill: parent; anchors.leftMargin: 22; anchors.rightMargin: 22
            Label { text: lab.pipeline; font.pixelSize: 12; color: "#64748b" }
            Item { Layout.fillWidth: true }
            Label { text: "右侧面板可滚动 · 滚轮拉近/拉远相机"; font.pixelSize: 11; color: "#8491a7" }
        }
    }
}
