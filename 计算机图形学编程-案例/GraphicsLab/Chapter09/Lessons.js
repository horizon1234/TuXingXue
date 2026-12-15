.pragma library

// 与 C++ 相同的朝向约定。求中心视线的主轴，用来检查 GPU 是否选择了预期的面。
function centerFace(p) {
    const yaw = p.yaw * Math.PI / 180
    const pitch = p.pitch * Math.PI / 180
    const v = [Math.sin(yaw) * Math.cos(pitch), Math.sin(pitch), -Math.cos(yaw) * Math.cos(pitch)]
    const length = v.map(value => Math.abs(value))
    const longest = Math.max.apply(null, length)
    if (length.filter(value => longest - value < 0.00001).length > 1)
        return "中心方向落在面边界附近"
    const axis = length.indexOf(longest)
    return "中心方向指向  " + (v[axis] > 0 ? "+" : "−") + "XYZ"[axis] + " 面"
}

var lessons = [
    {
        name: "六面查找", section: "9.1–9.3 · 立方体贴图", title: "眼睛在盒子里面",
        description: "起点朝向 −Z。向右转 90° 就看向 +X。立方体贴图用方向选面，朝上看还能找到 +Y 面。",
        code: "// 给采样器一个三维方向\nfragColor = texture(environment,\n                    direction);",
        observation: "保持俯仰为零，水平转到 45°，观察中心两侧的面。再把俯仰调到 80°。",
        animated: false,
        controls: [
            { key: "yaw", label: "水平转角 (°)", min: -180, max: 180, step: 1, value: 18 },
            { key: "pitch", label: "俯仰 (°)", min: -89, max: 89, step: 1, value: 12 },
            { key: "labels", label: "用坐标标记六面", value: true }
        ],
        readout: centerFace
    },
    {
        name: "天空盒", section: "9.3 · 程序 9.2", title: "让远山留在原处",
        description: "相机水平移动时，近处的环会移动，但远处群山的视差可忽略。天空盒只需保留视图矩阵的旋转。",
        code: "// 去掉平移，保留旋转\nmat3 rotation = mat3(view);\nvec3 direction = rotation * position;",
        observation: "来回横移相机，观察太阳相对画布的位置。开启错误示范，再看太阳是否跟着环一起滑动。",
        animated: false,
        controls: [
            { key: "travel", label: "相机横移", min: -1, max: 1, step: 0.05, value: 0 },
            { key: "drift", label: "错误示范 · 保留横移", value: false }
        ],
        readout: function(p) { return p.drift ? "有限盒壁  ·  山景出现视差" : "无限远背景  ·  忽略平移" }
    },
    {
        name: "环境反射", section: "9.4 · 程序 9.3", title: "让倒影随法线改变",
        description: "从眼睛向表面发出单位向量 I，反射方向由 I 和世界法线 N 决定。背景与倒影查的是同一个立方体贴图。",
        code: "// 位置与法线都在世界空间\nvec3 R = reflect(I, N);\nvec3 sky = texture(environment, R).rgb;",
        observation: "切到带坐标的六面，比较球的中心与边缘。再把反射权重降到 0，观察原有的漫反射底色。",
        animated: true,
        controls: [
            { key: "yaw", label: "相机绕行 (°)", min: -180, max: 180, step: 1, value: -12 },
            { key: "polish", label: "反射权重", min: 0, max: 1, step: 0.01, value: 0.93 },
            { key: "ring", label: "显示环面", value: true },
            { key: "labels", label: "用坐标标记六面", value: false }
        ],
        readout: function(p) { return "环境色 " + Math.round(100 * p.polish) + "%    ·    静态立方体贴图" }
    }
]
