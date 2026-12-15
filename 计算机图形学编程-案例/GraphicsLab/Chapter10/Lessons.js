.pragma library

// 三项实验共用角度参数，第一项还会按播放时间转动灯。
const angle = { key: "angle", label: "灯的起始方位 (°)", min: -180, max: 180, step: 1, value: -35 }
var lessons = [
    {
        name: "凹凸贴图", section: "10.1 · 程序 10.1", title: "让光斑沿着凹槽移动",
        description: "根据球面坐标计算周期函数的斜率。把坡度投到切平面内，再扰动光照用的法线。所有位置和三角形保持不变。",
        code: "// 移除梯度的径向分量\nvec3 slope = grad - N * dot(grad, N);\nN = normalize(N - slope * amount);",
        observation: "把强度调到零，再恢复到 0.65。留意高光的分裂和最外圈的轮廓，哪一个发生了变化？",
        animated: true,
        controls: [
            { key: "amplitude", label: "扰动强度", min: 0, max: 1.2, step: 0.05, value: 0.65 },
            { key: "frequency", label: "角频率", min: 4, max: 75, step: 1, value: 37 },
            angle
        ],
        readout: function(p, time) {
            return "灯的方位角  " + ((p.angle + 0.7 * time * 180 / Math.PI) % 360).toFixed(1) + "°"
        }
    },
    {
        name: "法线贴图", section: "10.2 · 程序 10.2", title: "把蓝紫色还原为法线",
        description: "RGB 存储切线空间的 XYZ 分量。把通道展开到 [−1, 1]，再由 T、B、N 三个基向量转到世界空间。面板只有两个三角形。",
        code: "// RGB → 切线空间 → 世界空间\nvec3 local = 2.0 * rgb - 1.0;\nvec3 N = normalize(tbn * local);",
        observation: "对照贴图原色、启用法线图和关闭效果。改变面板朝向，再反转绿色通道，观察纵向坡度的明暗变化。",
        animated: false,
        controls: [
            { key: "preview", label: "显示", options: ["应用法线", "贴图原色", "平滑面板"], value: 0 },
            { key: "yaw", label: "面板绕 Y 轴 (°)", min: -75, max: 75, step: 1, value: -20 },
            angle, { key: "flipGreen", label: "反转绿色通道", value: false }
        ],
        readout: function(p) { return "4 个顶点   ·   2 个三角形   ·   法线图 256 × 256" }
    },
    {
        name: "高度贴图", section: "10.3 · 程序 10.4", title: "让网格随高度改变",
        description: "读取同一纹理的 A 通道，在顶点阶段沿原法线改变位置。轮廓和实际三角面随之起伏。黄色表示相对较高的位置。",
        code: "// 顶点着色器从第 0 层读取高度\nfloat h = textureLod(map, uv, 0.0).a;\np += normal * (h - 0.5) * amplitude;",
        observation: "倾角调到 75°，把分段数从 4 增到 64。打开网格，辨认粗网格漏掉的山峰。",
        animated: false,
        controls: [
            { key: "segments", label: "每向分段数", min: 2, max: 96, step: 1, value: 56 },
            { key: "amplitude", label: "置换幅度", min: 0, max: 0.8, step: 0.01, value: 0.48 },
            { key: "tilt", label: "面板倾角 (°)", min: 0, max: 85, step: 1, value: 47 },
            { key: "edges", label: "显示网格", value: false }
        ],
        readout: function(p) {
            var n = p.segments
            return (n + 1) * (n + 1) + " 顶点   ·   " + 2 * n * n + " 三角形"
        }
    }
]
