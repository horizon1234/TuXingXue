import QtQuick
import QtQuick.Controls

// 开关的位置和颜色同时反映布尔值，关掉颜色也能分辨左右状态。
Switch {
    id: toggle
    padding: 0
    implicitHeight: 26
    implicitWidth: 40
    indicator: Rectangle {
        width: 40
        height: 22
        y: 2
        radius: 11
        color: toggle.checked ? "#365fec" : "#c7d1e4"
        border.color: toggle.visualFocus ? "#163dba" : "transparent"
        Rectangle {
            x: 3 + toggle.visualPosition * 18
            y: 3
            width: 16
            height: 16
            radius: 8
            color: "white"
        }
    }
}
