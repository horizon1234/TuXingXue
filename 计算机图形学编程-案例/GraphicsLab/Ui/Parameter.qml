import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 控件只在用户主动操作时写回数值。重置、动画和鼠标拖动可以共用同一条绑定。
ColumnLayout {
    id: row
    required property Course course
    required property var field
    readonly property bool flag: typeof field.value === "boolean"
    readonly property bool numeric: field.min !== undefined
    readonly property var current: course.parameters[field.key] ?? field.value
    spacing: 2

    RowLayout {
        Layout.fillWidth: true
        Label {
            Layout.fillWidth: true
            text: row.field.label
            font.pixelSize: 13
            color: "#304362"
        }
        Label {
            visible: row.numeric
            text: row.numeric ? Number(row.current).toFixed(row.field.step >= 1 ? 0 : 2) : ""
            font.bold: true
            color: "#335ce7"
        }
        FlagField {
            objectName: row.flag ? row.field.key : ""
            visible: row.flag
            checked: row.flag && row.current
            Accessible.name: row.field.label
            onToggled: row.course.setValue(row.field.key, checked)
        }
        OptionField {
            objectName: row.field.options ? row.field.key : ""
            visible: !!row.field.options
            model: row.field.options ?? []
            currentIndex: row.field.options ? row.current : 0
            implicitWidth: 144
            Accessible.name: row.field.label
            onActivated: index => row.course.setValue(row.field.key, index)
        }
    }
    RangeField {
        objectName: row.numeric ? row.field.key : ""
        visible: row.numeric
        Layout.fillWidth: true
        from: row.field.min ?? 0
        to: row.field.max ?? 1
        stepSize: row.field.step ?? 1
        value: row.numeric ? row.current : 0
        Accessible.name: row.field.label
        onPressedChanged: {
            if (pressed && row.field.key === "offset")
                row.course.playing = false
        }
        onMoved: row.course.setValue(row.field.key, value)
    }
}
