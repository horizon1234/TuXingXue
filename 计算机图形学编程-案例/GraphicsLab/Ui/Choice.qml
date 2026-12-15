import QtQuick
import QtQuick.Controls

// 导航、播放、重置等操作共用一种键盘焦点和悬停反馈。
Button {
    id: control
    property bool dark: false
    implicitWidth: Math.max(66, contentItem.implicitWidth + 28)
    implicitHeight: 36
    font.pixelSize: 14
    font.bold: highlighted
    background: Rectangle {
        radius: 7
        border.color: control.visualFocus ? "#6989ff" : "transparent"
        color: control.highlighted ? (control.down ? "#2045b9" : "#325eef")
              : control.dark ? (control.hovered ? "#405271" : "#233652")
              : control.hovered ? "#dee7ff" : "#e9eef7"
    }
    contentItem: Label {
        font: control.font
        text: control.text
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: control.highlighted || control.dark ? "white" : "#344968"
    }
}
