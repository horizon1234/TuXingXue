.pragma library

// 几何由 C++ 计算。这里按公式独立给出理论值，方便与画布上的方格交叉验证。
function fixed(number) {
    // 三角函数舍入后可能出现 -0.00。
    return Math.abs(number) < 0.005 ? "0.00" : number.toFixed(2)
}

var lessons = [
    {
        name: "变换顺序", section: "3.1–3.4 · 齐次坐标",
        title: "箭头是自转，还是公转？",
        description: "灰箭头从原点指向 (1, 0)。先缩放，再交换旋转 R 与平移 T。橙色为当前结果，青色为另一种顺序。虚线是各自的箭尖轨迹。",
        code: "// 列向量，右边先作用\nspin  = T * R * S;\norbit = R * T * S;",
        observation: "保持平移为 2、旋转为 90°。交换顺序，箭尖应从 (2, 1) 变成 (0, 3)。",
        animated: false,
        controls: [
            { key: "order", label: "作用顺序", options: ["先转再移", "先移再转"], value: 0 },
            { key: "angle", label: "旋转角度 (°)", min: -180, max: 180, step: 1, value: 90 },
            { key: "distance", label: "向右平移", min: 0, max: 2, step: 0.1, value: 2 },
            { key: "size", label: "缩放倍数", min: 0.5, max: 1.4, step: 0.1, value: 1 }
        ],
        readout: function(p) {
            var radians = p.angle * Math.PI / 180
            var radius = p.order ? p.size + p.distance : p.size
            var x = radius * Math.cos(radians) + (p.order ? 0 : p.distance)
            return "橙色箭尖  (" + fixed(x) + ",  " + fixed(radius * Math.sin(radians)) + ")"
        }
    },
    {
        name: "点积与叉积", section: "3.5 · 向量",
        title: "把投影与方向分开读",
        description: "青色 A 沿 +X，橙色 B 可转动，二者都是单位向量，画面放大两格。白色横线表示有符号投影，竖线表示 B 的 y 分量。",
        code: "// A 和 B 已归一化\nfloat x = dot(A, B);\nfloat y = cross(A, B).z;",
        observation: "依次取 +60° 和 −60°。横向投影相同，叉积沿 Z 轴的方向却相反。",
        animated: false,
        controls: [
            { key: "angle", label: "相对角度 (°)", min: -180, max: 180, step: 1, value: 60 },
            { key: "guides", label: "显示分量", value: true }
        ],
        readout: function(p) {
            var angle = p.angle * Math.PI / 180
            return "A·B = " + fixed(Math.cos(angle)) + "     (A×B)z = " + fixed(Math.sin(angle))
        }
    },
    {
        name: "投影", section: "3.6–3.8 · 坐标空间",
        title: "两面等宽的墙",
        description: "房屋正面宽度均为 2，橙墙到眼睛的距离为 6。保持镜头水平，只让青色房屋沿 −Z 远离相机。",
        code: "// d = −z_eye，透视除法\nx_ndc = x_clip / d;",
        observation: "间距设为 6，比较正面墙宽。切到正射投影时，两面墙应重新等宽。",
        animated: false,
        controls: [
            { key: "ortho", label: "投影方式", options: ["透视", "正射"], value: 0 },
            { key: "gap", label: "前后间距", min: 0, max: 8, step: 0.5, value: 6 }
        ],
        readout: function(p) {
            return "青墙宽度 / 橙墙宽度 = " + fixed(p.ortho ? 1 : 6 / (6 + p.gap))
        }
    },
    {
        name: "LookAt", section: "3.9 · 观察矩阵",
        title: "围绕固定目标移动相机",
        description: "相机沿水平圆周运动，始终看向 (0, 1, −2)。世界上方向固定为 +Y，两栋房子的模型矩阵保持不变。",
        code: "// V 变换整个世界\nview.lookAt(eye, target, up);\nclip = P * view * M * point;",
        observation: "改变方位角观察遮挡，再单独放大视场角。后者让更多地面进入画面，相机位置保持不变。",
        animated: false,
        controls: [
            { key: "yaw", label: "方位角 (°)", min: -180, max: 180, step: 1, value: -28 },
            { key: "rise", label: "高于目标", min: 0, max: 7, step: 0.1, value: 3 },
            { key: "fov", label: "垂直视场角 (°)", min: 35, max: 85, step: 1, value: 42 }
        ],
        readout: function(p) {
            var angle = p.yaw * Math.PI / 180
            return "eye = (" + fixed(8.5 * Math.sin(angle)) + ", " + fixed(1 + p.rise)
                    + ", " + fixed(-2 + 8.5 * Math.cos(angle)) + ")"
        }
    }
]
