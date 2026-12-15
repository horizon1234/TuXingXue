import QtQuick
import QtQuick.Controls

// 拖动和方向键都按 stepSize 取样，轨道与手柄共用同一个 visualPosition。
Slider {
    id: slider
    implicitHeight: 26
    snapMode: Slider.SnapAlways
    leftPadding: 0
    rightPadding: 0

    background: Rectangle {
        x: slider.handle.width / 2
        y: (slider.height - height) / 2
        width: slider.width - slider.handle.width
        height: 5
        radius: 2.5
        color: "#e3eaf6"
        Rectangle {
            width: parent.width * slider.visualPosition
            height: parent.height
            radius: 2.5
            color: "#456bf1"
        }
    }
    handle: Rectangle {
        width: 17
        height: width
        radius: width / 2
        x: slider.visualPosition * (slider.availableWidth - width)
        y: (slider.height - height) / 2
        color: slider.pressed ? "#d7e4ff" : "white"
        border.color: "#335eea"
        border.width: slider.visualFocus || slider.pressed ? 4 : 2
    }
}
