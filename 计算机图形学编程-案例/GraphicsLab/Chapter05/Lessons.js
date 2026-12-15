.pragma library

// 顶点着色器以 (0.5, 0.5) 为中心缩放 UV。两端各向外增加相同的距离。
function uvRange(p) {
    var half = p.repeatCount / 2
    return "S、T 范围  [" + (0.5 - half).toFixed(2) + ", " + (0.5 + half).toFixed(2) + "]"
}

var lessons = [
    {
        name: "贴图四棱锥", section: "5.1–5.7 · 程序 5.1",
        title: "给每个面角一个 UV",
        description: "山景从 PNG 读入纹理对象。每个侧面取图像底边的两个角和顶边中点，底面用整张图。片段着色器按插值后的 UV 取色。",
        code: "// C++：采样器指向第 0 单元\nm_program.setUniformValue(\"imageUnit\", 0);\n// 片段着色器：由 UV 得到颜色\nfragColor = texture(imageUnit, uv);",
        observation: "重复次数设为 1，把俯仰角调到 −90°，看完整的底图。再回到侧面，判断山景的哪些区域被裁掉了。",
        animated: true,
        readout: uvRange,
        controls: [
            { key: "pitch", label: "俯仰角 (°)", min: -90, max: 90, step: 1, value: 12 },
            { key: "repeatCount", label: "重复次数", min: 1, max: 6, step: 1, value: 1 },
            { key: "flip", label: "上下翻转 UV", value: false },
            { key: "checks", label: "换成棋盘格", value: false }
        ]
    }, {
        name: "环绕平铺", section: "5.10 · 图 5.18",
        title: "采样点越过图像边缘",
        description: "从中心向四周放大纹理坐标范围。中央山景保持原方向，外围由 S、T 两个轴上的环绕规则共同决定。",
        code: "// 两个方向都用同一种规则\nglTexParameteri(GL_TEXTURE_2D,\n    GL_TEXTURE_WRAP_S, mode);\nglTexParameteri(GL_TEXTURE_2D,\n    GL_TEXTURE_WRAP_T, mode);",
        observation: "保持 3 次平铺，切到镜像，沿竖直方向数一数倒悬的山。比较边缘拉伸与纯色边框在四角的差别。",
        animated: false,
        readout: uvRange,
        controls: [
            { key: "repeatCount", label: "重复次数", min: 1, max: 5, step: 0.25, value: 3 },
            { key: "wrap", label: "越界处理", options: ["重复", "镜像", "夹紧边缘", "边框色"], value: 1 }
        ]
    }, {
        name: "缩小过滤", section: "5.8–5.9 · Mipmap",
        title: "远处棋盘为何闪烁",
        description: "顶端一个屏幕像素覆盖多个纹元。纹理不断平移时，最近点取样容易在格子间跳动。三线性过滤会在相邻的两级 Mipmap 间混合。",
        code: "// 上传后一次性生成缩小版本\nglGenerateMipmap(GL_TEXTURE_2D);\n// 绘制前选择三线性过滤\nglTexParameteri(GL_TEXTURE_2D,\n    GL_TEXTURE_MIN_FILTER,\n    GL_LINEAR_MIPMAP_LINEAR);",
        observation: "用最近点观察顶部，再切三线性。斜视时对照各向异性过滤（AF），设备不支持时沿用三线性。",
        animated: true,
        readout: function(p) { return "每向 " + p.repeatCount * 16 + " 格  ·  棋盘纹理 512 × 512" },
        controls: [
            { key: "filter", label: "过滤方式", options: ["最近点", "线性", "三线性", "三线性 + AF"], value: 2 },
            { key: "tilt", label: "后倾角 (°)", min: 0, max: 78, step: 1, value: 62 },
            { key: "repeatCount", label: "重复次数", min: 1, max: 16, step: 1, value: 6 }
        ]
    }, {
        name: "透视校正", section: "5.11 · 习题 5.1",
        title: "对角线上的棋盘折痕",
        description: "同一平面沿左下到右上的对角线拆成两个三角形。两份 UV 在顶点处完全一致，光栅化时一份考虑裁剪坐标 w，另一份直接在屏幕上线性插值。",
        code: "// 顶点着色器的两种输出\nout vec2 smoothUV;\nnoperspective out vec2 screenUV;",
        observation: "先令后倾角为 0°，切换两种插值。再倾斜 55°，沿格线跨过对角线，找出发生折转的位置。",
        animated: false,
        readout: function(p) { return p.affine ? "noperspective  ·  屏幕线性" : "smooth  ·  透视校正" },
        controls: [
            { key: "tilt", label: "后倾角 (°)", min: 0, max: 75, step: 1, value: 55 },
            { key: "repeatCount", label: "图案缩放倍数", min: 0.25, max: 2, step: 0.25, value: 0.5 },
            { key: "affine", label: "取消透视校正", value: true }
        ]
    }
]
