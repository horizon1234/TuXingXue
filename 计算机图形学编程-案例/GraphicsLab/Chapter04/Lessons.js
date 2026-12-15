.pragma library

// 同一章分别观察属性来源、可见性、提交次数和节点间的矩阵继承。
var lessons = [
    {
        name: "顶点插值", section: "4.1–4.5 · 程序 4.1",
        title: "八个角，为什么读了 36 次？",
        description: "每面分成两个三角形。顶点着色器把局部坐标映射到 RGB，光栅器在三角形内部插值。切到分面模式会改用缓冲区里的明暗值。",
        code: "// 范围从 [−1, 1] 映到 [0, 1]\nvertexColor = 0.5 * position + 0.5;",
        observation: "暂停后打开线框，找出每个正方形的对角线。再关掉线框，比较渐变和纯色能提供哪些形体线索。",
        animated: true,
        controls: [
            { key: "color", label: "颜色来源", options: ["坐标渐变", "分面", "纯色"], value: 0 },
            { key: "yaw", label: "初始转角 (°)", min: -180, max: 180, step: 1, value: -32 },
            { key: "wire", label: "显示可见面线框", value: false }
        ],
        readout: function() { return "6 面 × 2 三角形 × 3 顶点 = 36 条记录" }
    },
    {
        name: "可见性", section: "4.5 / 4.11 · 深度与剔除",
        title: "谁能遮住谁？",
        description: "近处是橙色立方体，远处是青色立方体。深度测试逐样本比较远近，面剔除在光栅化前按三角形绕序筛选。",
        code: "// 深度越小越靠前\nglEnable(GL_DEPTH_TEST);\nglDepthFunc(GL_LESS);",
        observation: "保持剔除背面，先关闭深度测试再交换绘制顺序。两个物体都有正面，单靠剔除无法解决相互遮挡。",
        animated: false,
        controls: [
            { key: "depth", label: "开启深度测试", value: true },
            { key: "farFirst", label: "提交顺序", options: ["先近后远", "先远后近"], value: 0 },
            { key: "culling", label: "剔除", options: ["关闭", "背面", "正面"], value: 1 }
        ],
        readout: function(p) {
            return "重叠区域最终可见    " + ((p.depth || p.farFirst) ? "橙色" : "青色")
        }
    },
    {
        name: "实例化", section: "4.6 · 程序 4.2",
        title: "一次提交，多个副本",
        description: "每行摆放六个立方体。循环模式逐次更新 first，实例模式使用内置 gl_InstanceID。编号决定位置、转角和颜色。",
        code: "// 同一编号得到同一姿态\nint index = first + gl_InstanceID;",
        observation: "暂停后切换两种提交方式。逐个比较立方体，像素布局应保持一致。绘制调用次数减少，几何数量保持不变。",
        animated: true,
        controls: [
            { key: "rows", label: "行数", min: 1, max: 8, step: 1, value: 4 },
            { key: "batch", label: "提交方式", options: ["逐个循环", "实例化"], value: 1 }
        ],
        readout: function(p) {
            var count = p.rows * 6
            return count + " 个副本    " + (p.batch ? 1 : count) + " 次绘制    " + count * 12 + " 个三角形"
        }
    },
    {
        name: "矩阵栈", section: "4.7–4.8 · 程序 4.3 / 4.4",
        title: "让卫星继承行星位移",
        description: "中心是四棱锥，行星和卫星共用立方体。保存行星位置后再自转、缩放，绘完行星就弹栈。卫星从保留的位置继续变换。",
        code: "// 离开自身的旋转与缩放层\ntransforms.pop();\nauto parent = transforms.top();",
        observation: "暂停后改变初始相位，观察小轨道跟谁移动。恢复播放并改变行星自转速度，卫星轨道半径应保持不变。",
        animated: true,
        controls: [
            { key: "phase", label: "公转初相 (°)", min: -180, max: 180, step: 1, value: 22 },
            { key: "spin", label: "自转速度 (°/s)", min: 0, max: 180, step: 5, value: 75 },
            { key: "follow", label: "卫星跟随行星", value: true }
        ],
        readout: function(p) {
            return "小轨道半径 1.4    父节点 " + (p.follow ? "行星位置" : "世界原点")
        }
    }
]
