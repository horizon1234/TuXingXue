.pragma library

// 三组并排实验在同一帧共用网格、相机和光源，读数提示左右图各用了什么算法。
var lessons = [
    {
        name: "ADS 分解", section: "7.1 · 7.4",
        title: "逐项点亮金色环面",
        description: "环境光 A 给出底色。漫反射 D 随表面朝向变化。镜面反射 S 还取决于观察方向。",
        code: "// 背光处只有环境光\nfloat d = max(dot(N, L), 0.0);\nvec3 R = reflect(-L, N);",
        observation: "先只留 A，再依次打开 D 和 S。移动灯，哪一项始终不变？", animated: false,
        controls: [
            { key: "angle", label: "灯的方位角 (°)", min: -105, max: 105, step: 1, value: -35 },
            { key: "ambient", label: "A　环境光", value: true },
            { key: "diffuse", label: "D　漫反射", value: true },
            { key: "specular", label: "S　镜面反射", value: true }
        ],
        readout: function(p) {
            var terms = []
            if (p.ambient) terms.push("A")
            if (p.diffuse) terms.push("D")
            if (p.specular) terms.push("S")
            return terms.length ? "颜色 = " + terms.join(" + ") : "所有分量均关闭，环面为黑色"
        }
    },
    {
        name: "光源", section: "7.2 · 习题 7.4",
        title: "观察距离衰减与光锥",
        description: "定向光在各处方向相同。位置光随距离衰减。聚光灯还把直射光限制在朝向球心的锥体里。",
        code: "// d 是灯到表面点的距离\nfloat f = 1.0 / (1.0 + 0.09*d*d);",
        observation: "切换定向光后拉远灯，亮度会变吗？切回聚光灯，把半角减到 6°。", animated: false,
        controls: [
            { key: "kind", label: "光源", options: ["定向光", "位置光", "聚光灯"], value: 2 },
            { key: "angle", label: "灯的方位角 (°)", min: -90, max: 90, step: 1, value: -25 },
            { key: "distance", label: "灯到球心的距离", min: 1.5, max: 6, step: 0.1, value: 2.5 },
            { key: "cone", label: "聚光半角 (°)", min: 4, max: 45, step: 1, value: 16 }
        ],
        readout: function(p) {
            if (p.kind === 0) return "定向光不受距离和半角影响"
            // 球的半径为 1，最靠近灯的表面点到灯的距离为 d − 1。
            var nearest = p.distance - 1
            return "最近点的距离衰减因子 = " + (1 / (1 + 0.09 * nearest * nearest)).toFixed(3)
        }
    },
    {
        name: "材质", section: "7.3 · 程序 7.2、7.3",
        title: "比较两种高光公式",
        description: "左球用反射向量 R 与视线 V，右球用半程向量 H 与法线 N。两个球均逐片段计算光照。",
        code: "// L 与 V 都是单位向量\nvec3 H = normalize(L + V);\nfloat c = max(dot(N, H), 0.0);",
        observation: "先让两侧指数相同，再给右侧乘 3。比较高光的宽度和颜色。", animated: false,
        controls: [
            { key: "material", label: "材质", options: ["黄金", "青釉", "白银"], value: 1 },
            { key: "shine", label: "光泽指数 n", min: 2, max: 128, step: 1, value: 24 },
            { key: "angle", label: "灯的方位角 (°)", min: -90, max: 90, step: 1, value: -36 },
            { key: "match", label: "右侧指数乘 3", value: false }
        ],
        readout: function(p) {
            return "左 Phong · n = " + p.shine + "　右 Blinn-Phong · n = " + p.shine * (p.match ? 3 : 1)
        }
    },
    {
        name: "着色", section: "7.5 · 程序 7.1、7.2",
        title: "高光为何忽明忽暗",
        description: "左环先在顶点算完 ADS，再插值颜色。右环先插值位置和法线，再逐片段计算同一个 ADS 函数。",
        code: "// 片段阶段要重新归一化\nvec3 N = normalize(eyeNormal);",
        observation: "暂停在左环高光消失的时刻，开启细网格。轮廓与高光各有什么变化？", animated: true,
        controls: [
            { key: "angle", label: "摆动中心 (°)", min: -50, max: 50, step: 1, value: -10 },
            { key: "shine", label: "光泽指数 n", min: 2, max: 128, step: 1, value: 48 },
            { key: "fine", label: "细网格 (96 × 96)", value: false }
        ],
        readout: function(p, time) {
            var angle = p.angle + 40 * Math.sin(time)
            return "左 Gouraud　右 Phong　灯的方位角 " + angle.toFixed(1) + "°"
        }
    },
    {
        name: "光照与纹理", section: "7.6",
        title: "让高光保留灯的颜色",
        description: "两个球使用同一张平铺纹理 T。左球只把底色和漫反射乘以 T，右球把高光也染成纹理的颜色。",
        code: "// 左球的 S 单独叠加\nvec3 color = T * (A + D) + S;",
        observation: "调低光泽指数，等深蓝花纹经过高光。观察左侧白色光斑和右侧染色光斑。", animated: true,
        controls: [
            { key: "tiles", label: "纵向重复次数", min: 1, max: 8, step: 1, value: 3 },
            { key: "angle", label: "灯的方位角 (°)", min: -90, max: 90, step: 1, value: -30 },
            { key: "shine", label: "光泽指数 n", min: 2, max: 64, step: 1, value: 8 }
        ],
        readout: function() { return "左 T × (A + D) + S　右 T × (A + D + S)" }
    }
]
