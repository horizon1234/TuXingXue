.pragma library

// 每次插值都用同一个 t。读数用展开式计算，和 C++ 的逐层插值相互核对。
const curveFields = [
    { key: "t", label: "参数 t", min: 0, max: 1, step: 0.01, value: 0.35 },
    { key: "height", label: "控制点高度 h", min: -2, max: 2, step: 0.1, value: 2 },
    { key: "net", label: "控制折线", value: true },
    { key: "steps", label: "逐层插值", value: true }
]

function position(x, y) {
    return "白点 P(t) = (" + x.toFixed(3) + ", " + y.toFixed(3) + ")    ·    每格 0.5"
}

var lessons = [
    {
        name: "二次曲线", section: "11.1 · 图 11.1–11.3",
        title: "两轮插值定位白点",
        description: "灰色控制点为 (−2, −1)、(0, h)、(2, −1)。按比例 t 在两段上各取一个橙点，再在橙色线段上按同一比例取白点。",
        code: "// 每轮将相邻两点合为一点\nQ = (1-t)*A + t*B;\nR = (1-t)*B + t*C;\nP = (1-t)*Q + t*R;",
        observation: "设 t = 0.5，h = 2。白点只到 y = 0.5。把 h 减少 1，白点下降多少？",
        animated: false, controls: curveFields,
        readout: function(p) {
            return position(4*p.t - 2, -1 + 2*p.t*(1-p.t)*(p.height+1))
        }
    }, {
        name: "三次曲线", section: "11.2 · de Casteljau 算法",
        title: "沿三层插值找切线",
        description: "两端固定在 (−2, −1) 和 (2, 1)，中间点是 (−1, h) 和 (1, −h)。灰色的四点依次变成三个紫点、两个橙点和一个白点。",
        code: "// 每轮的参数不变\nwhile (points.size() > 1)\n    points = interpolate(points, t);",
        observation: "令 t = 0.5，改变高度。白点为何固定在原点？观察橙色线段怎样跟随切线转动。",
        animated: false, controls: curveFields,
        readout: function(p) {
            const t = p.t, s = 1-t
            return position(2*(t*t*t-s*s*s) + 3*t*s*(t-s),
                            t*t*t-s*s*s + 3*p.height*t*s*(s-t))
        }
    }, {
        name: "递归细分", section: "11.2 · 图 11.6–11.7",
        title: "用弦逼近三次曲线",
        description: "每轮在 t = 0.5 一分为二，再分别处理左右子曲线。橙色折线连接细分端点，青色参考线每隔 1/128 取一个样本。",
        code: "// 取插值三角表的两条边\nleft  = {p0, a0, b0, mid};\nright = {mid, b1, a2, p3};",
        observation: "比较第 0 层和第 1 层。中点刚好落在首尾连线上，单看它会漏掉两侧的弯曲。继续增加层数。",
        animated: false,
        controls: [
            { key: "depth", label: "二分层数", min: 0, max: 6, step: 1, value: 2 },
            { key: "height", label: "控制点高度 h", min: -2, max: 2, step: 0.1, value: 2 },
            { key: "net", label: "控制折线", value: false }
        ],
        readout: function(p) {
            const n = Math.pow(2, p.depth)
            return n + " 条弦    ·    " + (n + 1) + " 个不同的参数节点"
        }
    }, {
        name: "曲面控制网", section: "11.3–11.4 · 张量积",
        title: "两个参数张成曲面",
        description: "边缘的控制点高度为零，内部全部抬到 h。橙色连线是控制网，蓝色三角形是采样结果。二次网有一个内部点，三次网有四个。",
        code: "// 两个方向的权重相乘\nP += net[j * (order+1) + i]\n     * (bu[i] * bv[j]);",
        observation: "令 h = 1，比较二次与三次曲面的中心高度。再减少分段，区分控制点数量与三角形数量。",
        animated: false,
        controls: [
            { key: "cubic", label: "每向次数", options: ["二次", "三次"], value: 1 },
            { key: "height", label: "内部高度 h", min: -1, max: 1.5, step: 0.1, value: 1.4 },
            { key: "divisions", label: "每向分段", min: 2, max: 32, step: 1, value: 14 },
            { key: "net", label: "叠加控制网", value: true }
        ],
        readout: function(p) {
            return (p.cubic ? 16 : 9) + " 控制点  ·  " + 2*p.divisions*p.divisions
                   + " 三角形  ·  中心高度 " + (p.height * (p.cubic ? 9/16 : 1/4)).toFixed(3)
        }
    }
]
