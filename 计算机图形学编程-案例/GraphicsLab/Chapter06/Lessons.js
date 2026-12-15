.pragma library

// “展开”与“索引”两种提交路径应得到相同图像。这里显示实际送入缓冲区的数量。
function counts(p, sphere) {
    var n = Math.round(p.segments)
    var triangles = 2 * n * (sphere ? n - 1 : n)
    var vertices = p.indexed ? (n + 1) * (n + 1) : triangles * 3
    return vertices + " 顶点  ·  " + (p.indexed ? 3 * triangles : 0) + " 索引  ·  " + triangles + " 三角形"
}

var lessons = [
    {
        name: "经纬球", section: "6.1 · 程序 6.1",
        title: "把经纬网连成球面",
        description: "逐圈计算位置，相邻两圈之间用三角形填满。两极跳过面积为零的三角形。切换索引模式，比较顶点数与轮廓。",
        code: "// 单位球的位置向量就是法线\nmesh.vertices.push_back(\n    {point, point, {u, v}});",
        observation: "把分段数从 8 调到 32，先看外轮廓，再看靠近两极的棋盘格。提高精度能消除贴图拉伸吗？",
        animated: true,
        readout: function(p) { return counts(p, true) },
        controls: [
            { key: "segments", label: "每向分段数", min: 4, max: 64, step: 1, value: 14 },
            { key: "mode", label: "表面", options: ["曲面", "法线", "UV 棋盘"], value: 0 },
            { key: "edges", label: "叠加三角网", value: true },
            { key: "indexed", label: "使用索引缓冲", value: false }
        ]
    }, {
        name: "环面索引", section: "6.2 · 程序 6.2",
        title: "让小圆绕主轴旋转",
        description: "主半径固定为 0.7。先定位管道的中心线，再沿截面法线走一个管半径。棋盘沿主圆重复两次。观察每个网格中两枚三角形的公共边。",
        code: "// 四个点组成两个三角形\n{a, b, c}, {b, d, c}\n// 法线从管心出发\npoint = center + tubeRadius * normal;",
        observation: "保持分段数，增大管半径。圆孔缩小时，三角形数量会改变吗？暂停后切换索引，检查两种提交方式的图像。",
        animated: true,
        readout: function(p) { return counts(p, false) },
        controls: [
            { key: "segments", label: "每向分段数", min: 4, max: 64, step: 1, value: 22 },
            { key: "radius", label: "管半径", min: 0.08, max: 0.5, step: 0.01, value: 0.3 },
            { key: "edges", label: "叠加三角网", value: true },
            { key: "indexed", label: "使用索引缓冲", value: true }
        ]
    }, {
        name: "OBJ 晶体", section: "6.3 · 程序 6.3",
        title: "从三张属性表读取面角",
        description: "晶体文件用 v、vt、vn 分别记录位置、UV 和法线。面角 2/2/1 取三张表的第 2、2、1 项。展开后，每个面可以保留自己的法线。",
        code: "# Crystal.obj.txt 的首个三角面\nf 1/1/1 2/2/1 9/3/1",
        observation: "增大分离距离，沿面法线移开每片三角形。切到法线色，检查每片内部是否同色，再看相邻面。",
        animated: true,
        readout: function() { return "10 个位置  ·  16 个三角面  ·  48 个展开顶点" },
        controls: [
            { key: "gap", label: "沿法线分离", min: 0, max: 0.45, step: 0.01, value: 0.09 },
            { key: "mode", label: "表面", options: ["曲面", "法线", "UV 棋盘"], value: 1 },
            { key: "edges", label: "叠加三角网", value: false }
        ]
    }
]
