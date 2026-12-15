.pragma library

// 统计几何着色器输出的图元，尚未扣除裁剪、剔除和深度测试挡住的部分。
function triangles(p) { return 2 * p.segments * p.segments }
const divisions = { key: "segments", label: "每向分段", min: 6, max: 48, step: 1, value: 22 }
const cull = { key: "cull", label: "剔除背面", value: false }

var lessons = [
    {
        name: "充气与分离", section: "13.1–13.2 · 程序 13.1",
        title: "移动共享顶点会怎样？",
        description: "沿平滑顶点法线移动，每个面给共享点的位移相同。切到面法线后，每个三角形整体平移，边界逐渐分离。",
        code: "// 在几何着色器中选择方向\nvec3 n = separate ? face : vertexNormal[i];\np += amount * n;",
        observation: "暂停，设位移为 0.20。顶点法线模式下，管半径从 0.30 增至 0.50，孔半径从 0.40 减至 0.20。再切换法线类型。",
        animated: true,
        controls: [
            { key: "separate", label: "位移方向", options: ["顶点法线", "面法线"], value: 0 },
            { key: "amount", label: "位移", min: 0, max: 0.33, step: 0.01, value: 0.16 },
            divisions, cull
        ],
        readout: function(p) { return triangles(p) + " 个输入三角形   ·   每个输出 3 个顶点" }
    }, {
        name: "删除图元", section: "13.3 · 程序 13.2",
        title: "让某些三角形没有输出",
        description: "输入图元从 0 开始编号。遇到能被 k 整除的编号，直接结束调用。露出的暗色区域来自环面内壁。",
        code: "// 编号 0、k、2k … 被跳过\nif (gl_PrimitiveIDIn % k == 0)\n    return;",
        observation: "令 k = 3，开启背面剔除。比较开孔后露出的内壁与背景，判断哪些三角形真正被删除了。",
        animated: true,
        controls: [
            { key: "interval", label: "删除间隔 k", min: 2, max: 12, step: 1, value: 3 },
            divisions, cull
        ],
        readout: function(p) {
            const count = triangles(p), removed = Math.ceil(count / p.interval)
            return "输入 " + count + "    ·    删除 " + removed + "    ·    输出 " + (count-removed)
        }
    }, {
        name: "添加图元", section: "13.4 · 程序 13.3",
        title: "让一个面长出三个侧面",
        description: "先把形心沿面法线抬高得到顶点，再将它和原三角形的每条边相连。每个侧面单独计算法线，明暗显示立体起伏。",
        code: "// 每个侧面输出三个顶点\nsendPoint(p, n, base);\nsendPoint(q, n, base);\nsendPoint(peak, n, gold);\nEndPrimitive();",
        observation: "令高度归零，再缓慢抬高尖顶。切换网格密度，对照顶点发射次数和输入三角形数。",
        animated: true,
        controls: [
            { key: "amount", label: "尖顶高度", min: 0, max: 0.24, step: 0.01, value: 0.11 },
            { key: "segments", label: "每向分段", min: 6, max: 36, step: 1, value: 16 }
        ],
        readout: function(p) { return "输出 " + 3*triangles(p) + " 个三角形    ·    发射 " + 9*triangles(p) + " 次" }
    }, {
        name: "面转线", section: "13.5 · 程序 13.4",
        title: "从每个面画出一条法线",
        description: "输入仍是三角形，输出改为线条带。起点在面心，终点沿外法线延伸。额外绘制一轮实面，便可遮住背后的线。",
        code: "// 每个输入面最多输出两个顶点\nlayout(triangles) in;\nlayout(line_strip, max_vertices=2) out;",
        observation: "关闭底面，观察线条如何表现曲面形状。增大分段，比较线的总数和疏密变化。",
        animated: true,
        controls: [
            { key: "amount", label: "法线长度", min: 0.02, max: 0.32, step: 0.01, value: 0.17 },
            { key: "segments", label: "每向分段", min: 6, max: 64, step: 1, value: 28 },
            { key: "base", label: "先画底面", value: true }
        ],
        readout: function(p) { return triangles(p) + " 条法线    ·    线条阶段发射 " + 2*triangles(p) + " 次" }
    }
]
