.pragma library

// 三个可见性实验之后，依次观察三维坐标、分层噪声和动态切片。
var lessons = [
    {
        name: "雾", section: "14.1 · 程序 14.1", title: "把距离换成颜色权重",
        description: "四个等大的球在视觉空间中的深度分别是 4、6、8、10。着色器用片段到眼睛的实际距离，在表面色与雾色之间插值。",
        code: "// 线性雾的比例限制在 [0,1]\nfloat t = clamp((d-a)/(b-a), 0.0, 1.0);\ncolor = mix(color, haze, t);",
        observation: "关闭雾，确认远处球体还在。令起点为 2、终点为 10，先估算距离为 6 的位置有几成雾。",
        animated: false,
        controls: [
            { key: "start", label: "起雾距离", min: 0, max: 5, step: 0.1, value: 2 },
            { key: "end", label: "完全遮蔽距离", min: 6, max: 16, step: 0.1, value: 12 },
            { key: "fog", label: "启用距离雾", value: true }
        ],
        readout: function(p) {
            return "距离 6 处的雾色占比  " + (p.fog ? 100 * (6 - p.start) / (p.end - p.start) : 0).toFixed(1) + "%"
        }
    }, {
        name: "混合", section: "14.2 · 透明度", title: "谁在最后贡献颜色？",
        description: "青色圆片在远处，橙色圆片在近处。先画远片，再把近片按不透明度叠上去。两个圆的交叠区最能显出绘制顺序的影响。",
        code: "// RGB 使用源 alpha 混合\nvec3 result = src * a + dst * (1.0-a);",
        observation: "先保持深度写入关闭，交换绘制顺序。再先画近片并写入深度，远片的交叠部分能通过深度测试吗？",
        animated: false,
        controls: [
            { key: "alpha", label: "不透明度 α", min: 0, max: 1, step: 0.01, value: 0.65 },
            { key: "nearFirst", label: "提交顺序", options: ["先远后近", "先近后远"], value: 0 },
            { key: "writeDepth", label: "写入深度", value: false }
        ],
        readout: function(p) {
            if (p.nearFirst && p.writeDepth) return "交叠区的远片未通过深度测试"
            return "先画权重 " + (p.alpha * (1 - p.alpha)).toFixed(2) + "　后画权重 " + p.alpha.toFixed(2)
        }
    }, {
        name: "裁剪", section: "14.3 · 自定义平面", title: "看看环面的内壁",
        description: "沿切面方向计算有符号距离，保留距离非负的一侧。图元跨过平面时，硬件会求交并裁剪。橙色表示从内部看到的背面。",
        code: "// 顶点阶段，方向沿 X 轴时保留 x ≤ cut\ngl_ClipDistance[0] = cut\n    - dot(planeDirection, relative);",
        observation: "关闭橙色内壁，再打开。将切面倾角调回 0°，拖动切面，观察从哪个位置开始能看到内部。",
        animated: false,
        controls: [
            { key: "cut", label: "切面位置", min: -0.8, max: 1.1, step: 0.01, value: 0.32 },
            { key: "tilt", label: "切面倾角 (°)", min: 0, max: 90, step: 1, value: 37 },
            { key: "inside", label: "显示橙色内壁", value: true }
        ],
        readout: function(p) {
            const angle = p.tilt * Math.PI / 180
            return Math.cos(angle).toFixed(2) + " x + " + Math.sin(angle).toFixed(2)
                   + " (z + 4) ≤ " + p.cut.toFixed(2)
        }
    }, {
        name: "体纹理", section: "14.4 · 程序 14.4", title: "从三维空间取色",
        description: "把球面或环面放进 64³ 的纹理场。每个表面点用局部坐标 (x,y,z) 采样。纹理场中同时保存棋盘格、横条纹和随机数。",
        code: "// 局部位置映射到体纹理\nvec3 uvw = local * 0.5 + 0.5;\nuvw.z += shift;",
        observation: "选棋盘格，将深度偏移从 0 改为 0.125。预测黑白格如何交换，再切换横条纹，解释它为何不动。",
        animated: false,
        controls: [
            { key: "pattern", label: "体纹理通道", options: ["三维棋盘", "横条纹", "随机数"], value: 0 },
            { key: "shift", label: "深度偏移", min: 0, max: 1, step: 0.025, value: 0 },
            { key: "yaw", label: "转角 (°)", min: -90, max: 90, step: 1, value: 20 },
            { key: "ring", label: "换成环面", value: false }
        ],
        readout: function(p) { return "偏移 " + (64 * p.shift).toFixed(1) + " 个体素　·　每格宽 8 个体素" }
    }, {
        name: "材质", section: "14.5–14.7 · 噪声", title: "石纹与年轮如何生成",
        description: "大理石的条纹沿斜平面分布，木纹的条带绕 Z 轴形成。让分层噪声扰动相位，两种规则图案便有了自然的变化。",
        code: "// 每层的频率翻倍，振幅减半\np *= 2.0;\nweight *= 0.5;",
        observation: "先把扰动强度降至 0，再逐渐增加。保持强度不变，观察从 1 层增加到 5 层时哪些细节发生变化。",
        animated: true,
        controls: [
            { key: "pattern", label: "材料", options: ["大理石", "木材"], value: 0 },
            { key: "power", label: "扰动强度", min: 0, max: 2, step: 0.01, value: 1.25 },
            { key: "layers", label: "噪声层数", min: 1, max: 6, step: 1, value: 5 }
        ],
        readout: function(p) { return "最高频率为基础频率的 " + Math.pow(2, p.layers - 1) + " 倍" }
    }, {
        name: "云与溶解", section: "14.8–14.9", title: "平滑过渡与直接丢弃",
        description: "云层沿时间轴穿过三维噪声场，用平滑阈值控制颜色。换到溶解实验，低于阈值的片段会被丢弃，边缘涂成暖色。",
        code: "// 溶解时保留高密度片段\nif (density < threshold) discard;",
        observation: "将阈值从 0.3 调到 0.7。两种效果各自消失了什么？暂停动画，再检查细节随噪声层数的变化。",
        animated: true,
        controls: [
            { key: "dissolve", label: "显示方式", options: ["动态云层", "环面溶解"], value: 0 },
            { key: "threshold", label: "密度阈值", min: 0, max: 1, step: 0.01, value: 0.45 },
            { key: "layers", label: "噪声层数", min: 1, max: 6, step: 1, value: 5 }
        ],
        readout: function(p) { return p.dissolve ? "低于阈值时舍弃片段" : "用 smoothstep 生成柔和云缘" }
    }
]
