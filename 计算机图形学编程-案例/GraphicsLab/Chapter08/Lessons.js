.pragma library

// 三个阶段共享同一套灯和深度图规格，便于在不同视角下核对。
const angle = { key: "angle", label: "光源方位角 (°)", min: -180, max: 180, step: 1, value: -72 }
const quality = { key: "quality", label: "深度图边长", options: ["128", "256", "512", "1024"], value: 1 }
const mask = { key: "mask", label: "只看可见度", value: false }

var lessons = [
    {
        name: "悬浮阴影", section: "8.1–8.4", title: "环离地面有多高？",
        description: "青球始终贴地。向上移动橙环，地面上的影子会向背光方向移动。光线的水平分量与竖直分量之比是 1∶1.25。",
        code: "// 阴影只削弱直接光\nvec3 color = A + visibility * (D + S);",
        observation: "关闭阴影再移动环，试着判断何时落地。重新打开阴影，检查环正下方的地砖。",
        animated: false,
        controls: [
            { key: "gap", label: "环底离地高度", min: 0, max: 1.5, step: 0.05, value: 0.75 },
            angle, { key: "shadow", label: "显示阴影", value: true }
        ],
        readout: function(p) { return "相对落地时，影子平移 " + (p.gap / 1.25).toFixed(2) + " 个单位" }
    },
    {
        name: "深度图", section: "8.4–8.5 · 程序 8.1", title: "从灯的位置看过去",
        description: "第一轮只用深度附件。图像越亮，表面离光源的投影平面越近。第二轮让相机可见的每个点回查它在灯下的位置。",
        code: "// 从齐次光源坐标得到纹理坐标\nvec3 q = fromLight.xyz / fromLight.w;\nq = 0.5 * q + 0.5;",
        observation: "旋转灯，先找出环孔和地面，再关掉预览。对照相机视图，灯能看见影子下面的地砖吗？",
        animated: false,
        controls: [angle, quality, { key: "preview", label: "预览第一轮", value: true }],
        readout: function(p) { return "光源正射宽度 9    ·    每纹元 " + (9 / (128 << p.quality)).toFixed(4) + " 单位" }
    },
    {
        name: "深度偏差", section: "8.6 · 伪影", title: "消除条纹需要多少偏移？",
        description: "减少比较用的深度可以抑制自遮挡。减得过多，贴地的青球就像悬了起来。偏移滑块的单位为归一化深度的千分之一。",
        code: "// 单次比较，白色为可见\nbool lit = depth - bias <= nearest;",
        observation: "从零开始加偏移，找出地面条纹消失的最小值。切到 1024，再做一次。",
        animated: false,
        controls: [
            { key: "bias", label: "偏移 (× 0.001)", min: 0, max: 25, step: 0.1, value: 0 },
            quality, angle, mask
        ],
        readout: function(p) { return "bias = " + (p.bias / 1000).toFixed(4) + "    ·    近远面间距 14" }
    },
    {
        name: "PCF", section: "8.7 · 柔和阴影", title: "用邻域估计受光比例",
        description: "在中心纹元四周逐点做深度比较，再把可见的样本数除以总数。灰色表示只有部分样本可见。",
        code: "// 先比较，再平均\nlit += depth - bias <= nearest ? 1 : 0;\nfloat visibility = lit / (side * side);",
        observation: "在 256 级别开启可见度图，比较半径 0 和 3 时的边缘。保持半径，增大分辨率，软边宽度会怎样？",
        animated: false,
        controls: [
            { key: "radius", label: "采样半径", min: 0, max: 4, step: 1, value: 2 },
            quality, angle, mask
        ],
        readout: function(p) {
            var n = p.radius * 2 + 1
            return "每个片段  " + n + " × " + n + " = " + n * n + " 次比较"
        }
    }
]
