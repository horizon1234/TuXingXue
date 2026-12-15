.pragma library

// 以点的数组描述多边形和折线。数组的前两项是画布坐标，允许第三项保存深度。
function polygon(ctx, points, fill, edge, width) {
    ctx.beginPath()
    ctx.moveTo(points[0][0], points[0][1])
    for (let i = 1; i < points.length; ++i)
        ctx.lineTo(points[i][0], points[i][1])
    if (fill) {
        ctx.closePath()
        ctx.fillStyle = fill
        ctx.fill()
    }
    if (edge) {
        ctx.strokeStyle = edge
        ctx.lineWidth = width
        ctx.stroke()
    }
}

function disc(ctx, center, radius, color) {
    ctx.beginPath()
    ctx.arc(center[0], center[1], radius, 0, 2 * Math.PI)
    ctx.fillStyle = color
    ctx.fill()
}

// 将箭头尖端移到局部原点，再按方向旋转，三根坐标轴就能复用同一形状。
function arrow(ctx, start, end, color) {
    polygon(ctx, [start, end], null, color, 2.1)
    ctx.save()
    ctx.translate(end[0], end[1])
    ctx.rotate(Math.atan2(end[1] - start[1], end[0] - start[0]))
    polygon(ctx, [[1, 0], [-9, -4.4], [-7, 0], [-9, 4.4]], color)
    ctx.restore()
}

// 先画一个圆形渐变，再压成椭圆，给悬浮的几何体一层柔和的投影。
function shadow(ctx, x, y, radius, color) {
    ctx.save()
    ctx.translate(x, y)
    ctx.scale(1, 0.18)
    const blur = ctx.createRadialGradient(0, 0, 0, 0, 0, radius)
    blur.addColorStop(0, color)
    blur.addColorStop(1, "rgba(255,255,255,0)")
    disc(ctx, [0, 0], radius, blur)
    ctx.restore()
}
