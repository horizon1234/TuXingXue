.pragma library
.import "CoverShapes.js" as Shape

// 在规则 UV 网格上采样波形，纹理随网格弯曲，棋盘格数始终不变。
function clothPoint(u, v) {
    const height = 14 * Math.sin(3.45 * u + 0.65 * v)
    return [71 * u + 16 * v, 29 * v - 8 * u + height]
}

function cloth(ctx) {
    Shape.shadow(ctx, 5, 41, 81, "rgba(170,75,24,0.23)")
    const warm = ["#c95b2d", "#eb7141", "#ff9456", "#ffac54", "#ffb875"]
    const cream = ["#edb888", "#ffd4a6", "#ffe7c9", "#ffefd9", "#fff9ef"]
    for (let row = 0; row < 6; ++row) {
        for (let column = 0; column < 10; ++column) {
            const u = column / 5 - 1
            const v = row / 3 - 1
            const corners = [clothPoint(u, v), clothPoint(u + 0.2, v),
                             clothPoint(u + 0.2, v + 1 / 3), clothPoint(u, v + 1 / 3)]
            const palette = (row + column) % 2 === 0 ? warm : cream
            // 以波浪的斜率近似光照，为两种格子添加相同的明暗变化。
            const shade = Math.round(2 + 2 * Math.cos(3.45 * (u + 0.1) + 0.65 * v))
            Shape.polygon(ctx, corners, palette[shade], palette[shade], 0.8)
        }
    }
    for (const p of [clothPoint(-1, -1), clothPoint(1, -1), clothPoint(-1, 1), clothPoint(1, 1)]) {
        Shape.disc(ctx, p, 4.0, "#b45524")
        Shape.disc(ctx, p, 2.2, "white")
    }
}

// 绕主圆旋转小圆截面，先倾斜，再投影。坐标分量 z 只用来给面片排序。
function torusPoint(u, v) {
    const radius = 49 + 19 * Math.cos(v)
    const x = radius * Math.cos(u)
    const y = radius * Math.sin(u)
    const z = 19 * Math.sin(v)
    return [x, 0.56 * y - 0.83 * z, 0.83 * y + 0.56 * z]
}

function torus(ctx) {
    Shape.shadow(ctx, 3, 45, 78, "rgba(12,89,146,0.22)")
    ctx.save()
    ctx.rotate(-0.32)
    const faces = []
    const du = 2 * Math.PI / 28
    const dv = 2 * Math.PI / 14
    for (let row = 0; row < 14; ++row) {
        for (let col = 0; col < 28; ++col) {
            const u = col * du
            const v = row * dv
            const center = torusPoint(u + du / 2, v + dv / 2)
            const corners = [torusPoint(u, v), torusPoint(u + du, v),
                             torusPoint(u + du, v + dv), torusPoint(u, v + dv)]
            faces.push({ z: center[2], points: corners })
        }
    }
    // 目录是静态插画，用平均深度作画家排序。实验本身使用 OpenGL 深度缓冲。
    faces.sort((a, b) => a.z - b.z)
    const water = ctx.createLinearGradient(-24, -56, 31, 60)
    water.addColorStop(0, "#39d1d4")
    water.addColorStop(0.42, "#92ecf2")
    water.addColorStop(1, "#2594dc")
    for (const face of faces)
        Shape.polygon(ctx, face.points, water, "#126094", 0.93)
    ctx.restore()
}

function light(ctx) {
    // 软投影、球面明暗和镜面高光分三步画，对应第 7 章观察的不同因素。
    Shape.shadow(ctx, 30, 42, 65, "rgba(148,57,20,0.45)")
    for (let i = -1; i <= 1; ++i)
        Shape.arrow(ctx, [-73 + i * 15, -37 - i * 14], [-49 + i * 15, -15 - i * 14], "#f59a38")

    const sphere = ctx.createRadialGradient(-9, -26, 1, 12, -4, 48)
    sphere.addColorStop(0, "#fff2a0")
    sphere.addColorStop(0.32, "#ffb947")
    sphere.addColorStop(0.65, "#f8692c")
    sphere.addColorStop(0.9, "#bd333d")
    sphere.addColorStop(1, "#e35844")
    Shape.disc(ctx, [12, -4], 46, sphere)

    const spot = ctx.createRadialGradient(-7, -26, 1, -7, -26, 15)
    spot.addColorStop(0, "white")
    spot.addColorStop(0.3, "#fffbe9")
    spot.addColorStop(1, "rgba(255,255,255,0)")
    Shape.disc(ctx, [-7, -26], 15, spot)
}
