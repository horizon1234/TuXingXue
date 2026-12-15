.pragma library

// 每一步只引入一种主要变化。保持地板、相机和物体布局，便于比较光路。
var lessons = [
    {
        name: "工作组", section: "16.1 · 并行计算", title: "一组负责 8 × 8 个像素",
        description: "在小图上放大观察工作组。组号决定色块，组内编号决定亮度。图像的最后一组可能只有部分调用能写入。",
        code: "// 在 C++ 中向上取整\nint groupsX = (width + 7) / 8;\n// 着色器中排除越界像素\nif (pixel.x >= width) return;",
        observation: "固定高度 48，把宽度从 64 调到 65。新增一列像素，为何需要多派发 6 个工作组？",
        animated: false,
        controls: [
            { key: "columns", label: "图像宽度", min: 16, max: 128, step: 1, value: 65 },
            { key: "rows", label: "图像高度", min: 16, max: 96, step: 1, value: 48 },
            { key: "view", label: "着色依据", options: ["组与边界", "组内编号", "工作组号"], value: 0 }
        ],
        readout: function(p) {
            const x = Math.ceil(p.columns / 8), y = Math.ceil(p.rows / 8)
            return x + " × " + y + " 组   ·   越界调用 " + (64*x*y - p.columns*p.rows)
        }
    }, {
        name: "光线投射", section: "16.2.1–16.2.5 · 16.2.8", title: "沿射线找到最近的交点",
        description: "从每个像素中心发出一条射线，比较球、盒和地板的交点。将光线逆旋转到方块的局部空间，仍能用平行平面求交。",
        code: "// 用光线的参数比较距离\nif (t > EPS && t < hit.t)\n    hit = Hit(t, N, color, id);",
        observation: "在法线图中转动方块，观察不同面上的颜色。切深度图，较亮的表面更接近光线起点。",
        animated: false,
        controls: [
            { key: "angle", label: "方块转角 (°)", min: -90, max: 90, step: 1, value: 32 },
            { key: "view", label: "输出", options: ["表面色", "法线", "深度"], value: 0 },
            { key: "ortho", label: "正射相机", value: false }
        ],
        readout: function(p) { return p.ortho ? "起点不同，方向相同" : "同一眼点，方向随像素变化" }
    }, {
        name: "阴影", section: "16.2.6–16.2.10", title: "从交点再向灯发一条射线",
        description: "先计算环境光，再确认光源和当前点之间是否有遮挡。棋盘格取自地板交点的世界坐标，灯移动时它保持不动。",
        code: "// 灯后方的物体不会挡光\nif (blocker.t < distanceToLamp - EPS)\n    return ambient;",
        observation: "移动灯，看球的亮面与地面投影如何反向移动。关闭阴影后改变光泽指数，哪些明暗仍然保留？",
        animated: false,
        controls: [
            { key: "lamp", label: "灯的横坐标", min: -6, max: 6, step: 0.1, value: -3 },
            { key: "power", label: "光泽指数", min: 4, max: 128, step: 1, value: 72 },
            { key: "shadows", label: "启用阴影光线", value: true }
        ],
        readout: function(p) { return p.shadows ? "有遮挡时只保留环境光" : "只计算局部光照" }
    }, {
        name: "反射", section: "16.3.1 · 16.3.4", title: "球里还会映出另一颗球吗？",
        description: "蓝球和绿球都可以反射。每次命中时，先累加局部颜色分量，再把剩余权重传给反射方向。深度达到上限就以局部颜色结束。",
        code: "// 入射方向指向物体\nvec3 next = reflect(ray.dir, N);\n// 反射起点向外挪一小步\nvec3 origin = point + EPS * N;",
        observation: "把深度从 0 加到 1，再加到 2。观察大球里的小球、水平方向的棋盘和方块。",
        animated: false,
        controls: [
            { key: "depth", label: "最大次级深度", min: 0, max: 5, step: 1, value: 2 },
            { key: "mirror", label: "镜面反射比例", min: 0, max: 1, step: 0.01, value: 0.82 }
        ],
        readout: function(p) { return "连续反射 " + p.depth + " 次的权重上限  " + Math.pow(p.mirror, p.depth).toFixed(3) }
    }, {
        name: "玻璃折射", section: "16.3.2–16.3.7", title: "穿过一颗玻璃球需要几次折射？",
        description: "光线进入玻璃时使用 1/n，离开时改用 n。菲涅耳近似分配反射与透射权重。显式栈保存另一条尚未计算的光线。",
        code: "// N 总是迎着入射方向\nfloat eta = entering ? 1.0/ior : ior;\nvec3 T = refract(ray.dir, N, eta);",
        observation: "先关闭菲涅耳，比较深度 1 和 2。再把折射率从 1.5 降到 1，吸收设为 0，球内的格线如何变化？",
        animated: false,
        controls: [
            { key: "depth", label: "最大次级深度", min: 0, max: 5, step: 1, value: 4 },
            { key: "ior", label: "折射率 n", min: 1, max: 2.4, step: 0.01, value: 1.5 },
            { key: "absorption", label: "玻璃吸收强度", min: 0, max: 2, step: 0.05, value: 0.24 },
            { key: "fresnel", label: "菲涅耳反射", value: true }
        ],
        readout: function(p) {
            const r = (p.ior - 1) / (p.ior + 1)
            return "法向反射率 R₀  " + (p.fresnel ? (100*r*r).toFixed(2) : "0") + " %"
        }
    }
]
