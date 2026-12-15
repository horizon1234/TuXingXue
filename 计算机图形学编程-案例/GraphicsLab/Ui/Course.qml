import QtQuick
import "../Chapter02/Lessons.js" as Pipeline
import "../Chapter03/Lessons.js" as MathLab
import "../Chapter04/Lessons.js" as DataLab
import "../Chapter05/Lessons.js" as Textures
import "../Chapter06/Lessons.js" as Models
import "../Chapter07/Lessons.js" as Lights
import "../Chapter08/Lessons.js" as Shadows
import "../Chapter09/Lessons.js" as Sky
import "../Chapter10/Lessons.js" as Detail
import "../Chapter11/Lessons.js" as Bezier
import "../Chapter12/Lessons.js" as Tessellation
import "../Chapter13/Lessons.js" as Geometry
import "../Chapter14/Lessons.js" as Effects
import "../Chapter15/Lessons.js" as Water
import "../Chapter16/Lessons.js" as Tracing

// 一个 Course 持有当前实验。切换笔记、源码时保留实验参数和时间。
QtObject {
    id: course
    readonly property var chapters: [
        { number: 2, title: "OpenGL 图像管线", topic: "图元、片段与动画", lessons: Pipeline.lessons },
        { number: 3, title: "数学基础", topic: "向量、矩阵与相机", lessons: MathLab.lessons },
        { number: 4, title: "管理 3D 图形数据", topic: "顶点、实例与矩阵栈", lessons: DataLab.lessons },
        { number: 5, title: "纹理贴图", topic: "采样、过滤与透视校正", lessons: Textures.lessons },
        { number: 6, title: "3D 模型", topic: "球面、环面与 OBJ 文件", lessons: Models.lessons },
        { number: 7, title: "光照", topic: "光源、材质与着色", lessons: Lights.lessons },
        { number: 8, title: "阴影", topic: "深度贴图、偏移与柔和阴影", lessons: Shadows.lessons },
        { number: 9, title: "天空和背景", topic: "立方体贴图、天空盒与反射", lessons: Sky.lessons },
        { number: 10, title: "增强表面细节", topic: "凹凸、法线与高度贴图", lessons: Detail.lessons },
        { number: 11, title: "参数曲面", topic: "贝塞尔曲线、控制点与曲面", lessons: Bezier.lessons },
        { number: 12, title: "曲面细分", topic: "补丁、地形与细节级别", lessons: Tessellation.lessons },
        { number: 13, title: "几何着色器", topic: "移动、删除与生成图元", lessons: Geometry.lessons },
        { number: 14, title: "其他技术", topic: "雾、透明、裁剪与体噪声", lessons: Effects.lessons },
        { number: 15, title: "模拟水面", topic: "反射、折射、波浪与焦散", lessons: Water.lessons },
        { number: 16, title: "光线追踪和计算着色器", topic: "工作组、求交与次级光线", lessons: Tracing.lessons }
    ]
    property int group: 0
    readonly property string chapterId: String(number).padStart(2, "0")
    property bool home: true
    property int tab: 0
    property int number: 2
    readonly property var chapter: chapters[number - 2]
    property int index: 0
    readonly property var lesson: chapter.lessons[index]
    property var parameters: ({})
    property real time: 0
    property bool playing: false
    property real speed: 1
    property string sourceFile: ""
    // 切换实验时，标题与参数依次变化。等新参数齐全，才用新公式计算读数。
    readonly property string readout: {
        if (!lesson.controls.every(field => parameters[field.key] !== undefined))
            return ""
        return lesson.readout ? lesson.readout(parameters, time) : ""
    }

    function open(n, page) {
        group = Math.floor((n - 2) / 6)
        if (number !== n) {
            index = 0
            number = n
            sourceFile = ""
            reset()
        }
        tab = page
        home = false
    }

    function select(i) {
        index = i
        reset()
    }

    function openLesson(n, i) {
        open(n, 0)
        select(i)
    }

    function reset() {
        // 每条记录的 value 是教材实验的初始条件。重置不改写课程数据。
        let defaults = {}
        for (const field of lesson.controls)
            defaults[field.key] = field.value
        parameters = defaults
        time = 0
        speed = 1
        playing = lesson.animated
    }

    function setValue(key, value) {
        // 替换对象触发 QML 绑定更新，避免只修改 JS 内部字段而漏掉重绘。
        let next = Object.assign({}, parameters)
        next[key] = value
        parameters = next
        if (number === 2 && key === "offset") {
            playing = false
            time = value / 0.65
        }
    }

    function advance(seconds) {
        time += seconds * speed
        if (number === 2 && index === 4) {
            // 路程 2.2 对应一次往返，折返时不丢弃跨过边界的余量。
            let phase = (time * 0.65 + 0.55) % 2.2
            parameters = Object.assign({}, parameters, {offset: 0.55 - Math.abs(phase - 1.1)})
        }
    }
    Component.onCompleted: reset()
}
