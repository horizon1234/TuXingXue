import QtQuick
import "CoverArt.js" as Art

// 目录缩略图完全由几何图形组成。章节场景只在打开实验后才需要创建。
Rectangle {
    id: cover
    required property int chapter
    radius: 8
    color: Art.backgrounds[chapter - 2]

    Canvas {
        id: picture
        anchors.fill: parent
        antialiasing: true

        // 只在尺寸或章节改变时重画。圆点与画布中心对齐，主体保持原始宽高比。
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.translate(width / 2, height / 2)
            Art.grid(ctx, width, height)
            const scale = Math.min(width / 210, height / 130)
            ctx.scale(scale, scale)
            ctx.lineJoin = "round"
            ctx.lineCap = "round"
            Art.draw(ctx, cover.chapter)
        }
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
    }

    onChapterChanged: picture.requestPaint()
}
