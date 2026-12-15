.pragma library
.import "CoverShapes.js" as Shape
.import "CoverSurfaces.js" as Surface
.import "AdvancedCovers.js" as More

// 每章共用相同的画布中心和点阵间距。色相提示章节，轮廓则提示本章的实验。
var backgrounds = ["#e3edff", "#daf5ed", "#ebe7ff", "#ffeed8", "#d8eff9", "#ffebde",
                   "#e2eaff", "#d4f4fa", "#efe8ff", "#ffeddc", "#d9f6ed", "#e2ecff",
                   "#ffe6ec", "#dff5ff", "#e4eaff"]

function grid(ctx, width, height) {
    const countX = Math.floor((width / 2 - 7) / 14)
    const countY = Math.floor((height / 2 - 7) / 14)
    for (let x = -countX; x <= countX; ++x) {
        for (let y = -countY; y <= countY; ++y)
            Shape.disc(ctx, [x * 14, y * 14], 0.9, "rgba(39,75,127,0.18)")
    }
}

function draw(ctx, chapter) {
    const painters = [triangle, coordinates, cubes, Surface.cloth, Surface.torus, Surface.light,
                      More.shadow, More.sky, c => More.surface(c, true), More.curve,
                      c => More.surface(c, false), More.triangles, More.layers, More.water, More.rays]
    painters[chapter - 2](ctx)
}

function triangle(ctx) {
    const a = [-65, 40], b = [66, 28], c = [1, -46]
    // 虚线表示原先的位置，实心顶点对应顶点着色器写入的三个坐标。
    ctx.setLineDash([3, 4])
    Shape.polygon(ctx, [[-77, 22], [47, 48], [23, -46], [-77, 22]], null, "#7591c2", 1.5)
    ctx.setLineDash([])

    const base = ctx.createLinearGradient(-56, 0, 57, 0)
    base.addColorStop(0, "#1962f8")
    base.addColorStop(0.55, "#8956fb")
    base.addColorStop(1, "#ff6a8d")
    Shape.polygon(ctx, [a, b, c], base)
    const top = ctx.createLinearGradient(0, -43, 0, 35)
    top.addColorStop(0, "#12dabe")
    top.addColorStop(1, "rgba(50,200,255,0)")
    Shape.polygon(ctx, [a, b, c], top)
    for (const point of [a, b, c]) {
        Shape.disc(ctx, point, 6.1, "#263c82")
        Shape.disc(ctx, point, 3.8, "white")
    }
}

function coordinates(ctx) {
    // 用斜投影表示局部立方体。三根箭头穿过中心，弧线提示旋转方向。
    const origin = [0, 0]
    Shape.arrow(ctx, origin, [0, -55], "#138674")
    Shape.arrow(ctx, origin, [73, 31], "#d65a41")
    Shape.arrow(ctx, origin, [-67, 45], "#405ee0")

    const top = [[-37, -26], [-4, -43], [37, -20], [4, -3]]
    const bottom = top.map(p => [p[0], p[1] + 45])
    Shape.polygon(ctx, bottom, "rgba(26,166,142,0.12)", "#42af99", 1.3)
    ctx.setLineDash([3, 3])
    Shape.polygon(ctx, [top[1], bottom[1]], null, "#42af99", 1.2)
    ctx.setLineDash([])

    const colors = ["rgba(36,204,175,0.31)", "rgba(12,151,147,0.31)"]
    for (let i = 0; i < 2; ++i) {
        const j = i * 2
        Shape.polygon(ctx, [top[j], top[3], bottom[3], bottom[j]], colors[i], "#007b75", 1.7)
    }
    Shape.polygon(ctx, top, "rgba(119,239,202,0.45)", "#007b75", 1.7)
    for (const p of top)
        Shape.disc(ctx, p, 2.6, "#007b75")

    ctx.beginPath()
    ctx.moveTo(-56, 7)
    ctx.bezierCurveTo(-90, -18, -45, -36, -18, -36)
    ctx.strokeStyle = "#119680"
    ctx.lineWidth = 2.4
    ctx.stroke()
    Shape.arrow(ctx, [-28, -35.5], [-14, -36], "#119680")
}

// 每个立方体只需三个可见面。面朝向相同的部分取相同亮度。
function cube(ctx, x, y, accent) {
    const colors = accent ? ["#ffd395", "#ff966d", "#ea655f"] : ["#a39aff", "#7564e7", "#4838ab"]
    ctx.save()
    ctx.translate(x, y)
    Shape.polygon(ctx, [[-23, -11], [0, -22], [23, -11], [0, 0]], colors[0])
    Shape.polygon(ctx, [[-23, -11], [0, 0], [0, 22], [-23, 11]], colors[1])
    Shape.polygon(ctx, [[23, -11], [0, 0], [0, 22], [23, 11]], colors[2])
    ctx.restore()
}

function cubes(ctx) {
    Shape.shadow(ctx, 0, 46, 73, "rgba(59,43,146,0.28)")
    // 两层各四个实例，由远及近覆盖前一层，突出重复几何与实例参数的关系。
    for (let layer = 0; layer < 2; ++layer) {
        const y = layer ? -16 : 16
        cube(ctx, 0, y - 15, false)
        cube(ctx, -31, y, false)
        cube(ctx, 31, y, false)
        cube(ctx, 0, y + 15, layer === 1)
    }
}
