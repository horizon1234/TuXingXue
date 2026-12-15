.pragma library

// 第一次固定混合比例，第二次拆开看中间图，第三次改变法线，最后观察池底。
var lessons = [
    {
        name: "水面与池底", section: "15.1–15.2", title: "先分清两层平面",
        description: "水面固定在 y = 0，水下铺着棋盘砖。用一个固定权重混合空气侧倒影和水下场景。改变水深时，浮球与环的位置保持不变。",
        code: "// 提高 k，倒影越明显\nvec3 water = mix(floorColor, mirrorColor, k);",
        observation: "把反射比例设为 0，只看池底。再调到 1，检查倒影如何接到浮球底部。增大水深能改变倒影位置吗？",
        animated: false,
        controls: [
            { key: "height", label: "相机高度", min: 0.65, max: 5, step: 0.05, value: 2.2 },
            { key: "depth", label: "水深", min: 0.5, max: 3, step: 0.05, value: 1.5 },
            { key: "ratio", label: "反射比例", min: 0, max: 1, step: 0.01, value: 0.48 }
        ],
        readout: function(p) { return "池底 y = −" + p.depth.toFixed(2) + "　·　透射权重 " + (1 - p.ratio).toFixed(2) }
    }, {
        name: "双通道", section: "15.2 · 15.4", title: "拆开两张中间图",
        description: "反射图关于水面镜像水上的景物，透射图从原相机观察池底。合成时，菲涅尔近似让掠射角处的倒影更明显。",
        code: "// 从裁剪坐标定位纹理\nvec2 uv = clip.xy / clip.w * 0.5 + 0.5;\n// F 是反射比例\ncolor = mix(transmit, reflectColor, F);",
        observation: "对照两张原图，切回合成再降低相机。开关菲涅尔，观察靠近水平方向的反射强度。",
        animated: false,
        controls: [
            { key: "channel", label: "显示通道", options: ["合成", "反射图", "透射图"], value: 0 },
            { key: "height", label: "相机高度", min: 0.65, max: 5, step: 0.05, value: 1.35 },
            { key: "fresnel", label: "角度相关反射", value: true }
        ],
        readout: function(p) {
            if (p.channel) return "查看 FBO 颜色附件，未经水面合成"
            const cosine = p.height / Math.sqrt(5.4 * 5.4 + p.height * p.height)
            const factor = 0.02 + 0.98 * Math.pow(1 - cosine, 5)
            return "水面原点反射权重  " + (p.fresnel ? factor : 0.35).toFixed(3)
        }
    }, {
        name: "波浪", section: "15.3–15.5", title: "从高度差估算法线",
        description: "沿 x、z 方向分别采样相邻点的高度，近似水面斜率。法线用于高光与反射，还可偏移两张纹理的查找位置。",
        code: "// hx、hz 是两个方向的斜率\nvec3 N = normalize(vec3(-hx, 1.0, -hz));\nvec2 delta = 0.14 * N.xz;",
        observation: "先显示法线，把波高倍率调到 0，水面应呈均匀的浅绿色。调回 1 后关闭采样扭曲，观察砖缝和高光。",
        animated: true,
        controls: [
            { key: "strength", label: "波高倍率", min: 0, max: 2.5, step: 0.05, value: 1.25 },
            { key: "distort", label: "扭曲采样位置", value: true },
            { key: "fresnel", label: "角度相关反射", value: true },
            { key: "normals", label: "显示法线", value: false }
        ],
        readout: function(p) { return p.normals ? "法线颜色 = 0.5 × N + 0.5" : "高度差采样间距 0.13　·　平面顶点保持不动" }
    }, {
        name: "焦散", section: "15.4 · 15.6", title: "把亮纹留在水下",
        description: "池底用噪声扰动两组细亮纹，近似焦散。水中路径越长，原色保留得越少。可潜到水下，绕过水面直接查看池底。",
        code: "// k 表示单位长度的衰减系数\nfloat T = exp(-k * path);\ncolor = mix(waterTint, floorColor, T);",
        observation: "暂停动画，关闭焦散，检查哪些高亮消失。将衰减系数调到 0，再比较近处和远处的砖色。",
        animated: true,
        controls: [
            { key: "diving", label: "相机潜入水下", value: true },
            { key: "caustics", label: "焦散强度", min: 0, max: 1.6, step: 0.05, value: 1.0 },
            { key: "attenuation", label: "衰减系数", min: 0, max: 0.9, step: 0.01, value: 0.18 },
            { key: "depth", label: "水深", min: 0.8, max: 2.5, step: 0.05, value: 1.5 }
        ],
        readout: function(p) { return "水中走过 3 个单位后，原色保留 " + (100 * Math.exp(-3 * p.attenuation)).toFixed(1) + "%" }
    }
]
