import QtQuick
import QtQuick.Controls

// 仍然使用 ComboBox 的模型、弹出层和键盘行为，只统一静止状态的外观。
ComboBox {
    id: box
    implicitHeight: 34
    font.pixelSize: 13
    leftPadding: 12
    rightPadding: 27
    contentItem: Label {
        text: box.displayText
        color: "#244591"
        font: box.font
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    indicator: Item {
        width: 12
        height: 12
        x: box.width - 24
        y: (box.height - height) / 2
        Rectangle { x: 0; y: 5; width: 8; height: 2; rotation: 45; color: "#4668a7" }
        Rectangle { x: 5; y: 5; width: 8; height: 2; rotation: -45; color: "#4668a7" }
    }
    background: Rectangle {
        radius: 6
        color: box.hovered ? "#e8effe" : "#f2f6fe"
        border.color: box.visualFocus ? "#476fee" : "#d5dff1"
    }
}
