.pragma library

// 数量读数对应一次实面绘制，叠加线框会另外提交一次。
const wire = { key: "wire", label: "叠加三角网", value: true }
const level = { key: "level", label: "统一层级", min: 2, max: 64, step: 1, value: 12 }

function counts(p) {
    return "每边 " + p.level + " 段    ·    " + 2*p.level*p.level + " 个三角形"
}

var lessons = [
    {
        name: "内外层级", section: "12.1 · 程序 12.1",
        title: "把补丁分成三角形",
        description: "外层级控制四条边，内层级控制内部采样密度。硬件路径先执行控制着色器 TCS，细分器生成参数点，再由评估着色器 TES 计算位置。",
        code: "// TCS 分别指定边界与内部\ngl_TessLevelOuter[0] = outerLevel;\ngl_TessLevelInner[0] = innerLevel;",
        observation: "固定外层为 6，内层从 2 增至 12。沿外边数线段，观察内部如何与边界相接。",
        animated: false,
        controls: [
            { key: "outer", label: "外层级", min: 2, max: 24, step: 1, value: 6 },
            { key: "level", label: "内层级", min: 2, max: 24, step: 1, value: 12 }, wire
        ],
        readout: function(p) {
            return "边界 " + 4*p.outer + " 个点    ·    内部 " + (p.level-1)*(p.level-1) + " 个点"
        }
    }, {
        name: "双三次曲面", section: "12.2 · 程序 12.2",
        title: "用十六个控制点弯曲补丁",
        description: "延用第 11 章的控制网。内部四点等高，四边保持零高度。每个生成的参数点都用十六项权重计算实际位置。",
        code: "// TES 用两个方向的权重求和\npoint += control[4*j+i]\n       * uWeights[i] * vWeights[j];",
        observation: "令高度为 1，先看层级 2，再调高到 32。比较奇数和偶数层级能否恰好采到中心最高点。",
        animated: false,
        controls: [
            { key: "height", label: "内部高度", min: -1.3, max: 1.8, step: 0.1, value: 1.5 },
            level, wire
        ],
        readout: counts
    }, {
        name: "高度贴图", section: "12.3 · 程序 12.3",
        title: "用采样密度找回山峰",
        description: "一张 256 × 256 的灰度图记录地势，纹理红色分量控制每个生成顶点的高度。光照使用实际三角形的面法线。",
        code: "// 在生成顶点后，投影之前\np.y += amplitude *\n    textureLod(heights, uv, 0.0).r;",
        observation: "关闭网格，把层级从 4 调到 48。观察山脊轮廓的变化。再让高度归零，所有采样点会回到同一平面。",
        animated: false,
        controls: [
            { key: "level", label: "统一层级", min: 2, max: 64, step: 1, value: 32 },
            { key: "height", label: "高度倍率", min: 0, max: 1, step: 0.05, value: 0.72 },
            { key: "wire", label: "叠加三角网", value: false }
        ],
        readout: counts
    }, {
        name: "地形 LOD", section: "12.4 · 程序 12.5",
        title: "根据屏幕上的边长分配细节",
        description: "把地形拆成 4 × 4 块。开启 LOD 时，每条边按屏幕上的像素长度决定段数，内层取四边最大值。关闭时统一为 12 级。",
        code: "// 每段的目标长度越大，所需段数越少\nlevel = clamp(ceil(lengthPx / pixels),\n              2.0, 32.0);",
        observation: "固定相机，改变目标段长，再关闭 LOD。比较远端密度。共享边的两块地形怎样避免出现裂缝？",
        animated: false,
        controls: [
            { key: "adaptive", label: "按屏幕边长细分", value: true },
            { key: "pixels", label: "目标段长 (px)", min: 4, max: 32, step: 1, value: 14 },
            { key: "distance", label: "相机距离", min: 3.8, max: 8, step: 0.1, value: 4.2 },
            wire
        ],
        readout: function(p) { return p.adaptive ? "16 个补丁   ·   各边 2–32 段" : "16 × 2 × 12² = 4608 个三角形" }
    }
]
