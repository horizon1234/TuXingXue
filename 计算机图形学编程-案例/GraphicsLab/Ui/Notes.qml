import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import GraphicsLab 1.0

Rectangle {
    id: page
    objectName: "reader"
    required property Course course
    color: "white"
    border.color: "#dfe5ef"
    radius: 12
    readonly property string body: Reader.notes(course.number)
    // 标题已在上方导航中显示。图解放在正文前，跟随可用宽度缩放。
    readonly property int firstSection: body.indexOf("\n## ")
    onBodyChanged: scroll.contentItem.contentY = 0

    function follow(link) {
        const path = decodeURIComponent(link)
        if (path.startsWith("source:")) {
            course.sourceFile = path.slice(7)
            course.tab = 2
        } else {
            const target = path.match(/第(0[2-9]|1[0-6])章/)
            if (target) course.open(Number(target[1]), 1)
        }
    }

    component Article: TextEdit {
        Layout.fillWidth: true
        readOnly: true
        selectByMouse: true
        textFormat: TextEdit.MarkdownText
        wrapMode: TextEdit.Wrap
        color: "#253752"
        font.pixelSize: 16
        onLinkActivated: link => page.follow(link)
    }

    ScrollView {
        id: scroll
        objectName: "notesScroll"
        anchors.fill: parent
        anchors.margins: 14
        contentWidth: availableWidth
        clip: true
        ColumnLayout {
            width: Math.min(900, scroll.availableWidth - 50)
            x: (scroll.availableWidth - width) / 2
            spacing: 18
            Article {
                objectName: "intro"
                Layout.topMargin: 12
                text: page.body.slice(page.body.indexOf("\n") + 1, page.firstSection).trim()
            }
            Image {
                Layout.fillWidth: true
                Layout.preferredHeight: width * implicitHeight / Math.max(implicitWidth, 1)
                fillMode: Image.PreserveAspectFit
                source: "qrc:/Notes/Chapter" + page.course.chapterId + ".svg"
            }
            Article {
                Layout.bottomMargin: 36
                text: page.body.slice(page.firstSection)
            }
        }
    }
}
