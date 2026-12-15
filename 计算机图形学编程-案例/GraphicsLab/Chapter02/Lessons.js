.pragma library

// 按教材顺序编排。控件的 key 对应 PipelineScene.cpp 中 frame.value 的参数。
var lessons = [
    {
        name: "清屏", section: "2.1.1 · 程序 2.1", title: "颜色缓冲里有什么？",
        description: "清屏分成两步。先设置一个 RGBA 值，再指定要清除的缓冲区。这里还没有提交任何顶点。",
        code: "// 保存颜色，再写入整个缓冲区\nglClearColor(r, g, b, 1.0f);\nglClear(GL_COLOR_BUFFER_BIT);",
        observation: "默认是教材中的红色。将绿色加到 1，猜猜看，屏幕会变成什么颜色？",
        animated: false,
        controls: [
            { key: "red", label: "红色 R", min: 0, max: 1, step: 0.01, value: 1 },
            { key: "green", label: "绿色 G", min: 0, max: 1, step: 0.01, value: 0 },
            { key: "blue", label: "蓝色 B", min: 0, max: 1, step: 0.01, value: 0 }
        ],
        readout: function(p) {
            return "RGB 8 位   (" + Math.round(p.red * 255) + ", "
                    + Math.round(p.green * 255) + ", " + Math.round(p.blue * 255) + ")"
        }
    },
    {
        name: "中心点", section: "2.1.2 · 程序 2.2", title: "一个顶点能覆盖多少像素？",
        description: "顶点着色器写出位置和点的边长。光栅化把一个点展开成正方形，片段着色器再给它上色。",
        code: "// 顶点着色器控制边长\ngl_PointSize = pointSize;\n// C++ 只提交一个点\nglDrawArrays(GL_POINTS, 0, 1);",
        observation: "将边长从 30 改为 60。面积变为原来的四倍，提交的顶点数保持为 1。实际边长受显卡上限约束。",
        animated: false,
        controls: [
            { key: "side", label: "边长 (px)", min: 1, max: 128, step: 1, value: 30 },
            { key: "x", label: "横坐标", min: -1, max: 1, step: 0.01, value: 0 },
            { key: "y", label: "纵坐标", min: -1, max: 1, step: 0.01, value: 0 }
        ],
        readout: function(p) { return "请求覆盖  " + p.side * p.side + " px²  ·  裁剪前" }
    },
    {
        name: "片段着色", section: "2.1.5–2.1.7 · 片段坐标", title: "让条纹露出坐标",
        description: "仍然只画一个点。用窗口坐标除以条宽再向下取整，得到条纹编号，按奇偶性在橙色和青色间切换。",
        code: "// 在片段着色器中按列编号\nfloat i = floor(coord / width);\nfloat t = mod(i, 2.0);",
        observation: "调节宽度，再从竖纹切到横纹。条纹起点按整个帧缓冲计算，改变窗口大小也会影响图案。",
        animated: false,
        controls: [
            { key: "axis", label: "方向", options: ["竖纹", "横纹"], value: 0 },
            { key: "width", label: "条宽 (px)", min: 1, max: 32, step: 1, value: 12 },
            { key: "side", label: "边长 (px)", min: 16, max: 192, step: 1, value: 96 }
        ],
        readout: function(p) { return "一个完整周期  " + 2 * p.width + " px" }
    },
    {
        name: "三角形", section: "2.4 · 程序 2.5", title: "让三个顶点组成一个面",
        description: "gl_VertexID 依次取 0、1、2。顶点着色器用编号查表，每次输出一个位置。切换形状时只需移动顶点 2。",
        code: "// 按调用编号获取三个坐标\nvec2 p = vertices[gl_VertexID];\n// C++ 将三点组装成三角形\nglDrawArrays(GL_TRIANGLES, 0, 3);",
        observation: "先看三个点，再切换到线框和填充。试着指出从直角变为等腰时，哪一个坐标分量发生了变化。",
        animated: false,
        controls: [
            { key: "shape", label: "形状", options: ["直角", "等腰"], value: 0 },
            { key: "mode", label: "显示", options: ["填充", "线框", "顶点"], value: 0 },
            { key: "scale", label: "缩放倍数", min: 0.2, max: 1.8, step: 0.05, value: 1 }
        ],
        readout: function(p) {
            const x = p.shape ? 0 : 0.37 * p.scale
            return "顶点 2   (" + x.toFixed(2) + ", " + (0.40 * p.scale).toFixed(2) + ")"
        }
    },
    {
        name: "水平动画", section: "2.5 · 程序 2.6", title: "用时间驱动 uniform",
        description: "改变绘制前上传的 offset，三个顶点便会一起移动。播放时按经过的秒数更新。拖动偏移滑块会暂停，便于逐帧检查。",
        code: "// 每次绘制前更新同一个值\nprogram.setUniformValue(\"offset\", x);\n// 顶点着色器保持形状不变\np.x += offset;",
        observation: "偏移为 0.5 时，向右移动了画布宽度的四分之一。切换播放速度，检查折返位置会不会变化。",
        animated: true,
        controls: [
            { key: "offset", label: "水平偏移", min: -0.55, max: 0.55, step: 0.01, value: 0 },
            { key: "shape", label: "形状", options: ["直角", "等腰"], value: 0 }
        ],
        readout: function(p) { return "offset = " + p.offset.toFixed(2) + "    ·    Δx = " + (p.offset * 50).toFixed(1) + "% 画布宽度" }
    }
]
