# 图形学实验室

《计算机图形学编程（使用 OpenGL 和 C++）》第 2 版配套实验，第 2～16 章共 62 项。C++17 组织图形数据，GLSL 实现着色与计算，Qt Quick / QML 负责目录、参数、读数和笔记。15 章共用一个应用程序。

## 直接打开

在本目录双击 `artifacts/GraphicsLab-02-16/GraphicsLab.exe`。移动程序时复制整个 `artifacts/GraphicsLab-02-16` 文件夹，保留同目录的 DLL、插件和 QML 模块。程序内置[精华笔记](../../计算机图形学编程-精华笔记/README.md)、SVG 图解、着色器、山景纹理和晶体模型，离线即可运行。

1. 在「图形基础」「光影与几何」「综合应用」中选择章节卡片，或点「精华笔记」直接阅读。左侧随时可以换章。最后一组还可直接点具体实验的名字。
2. 先按「试一试」预测结果，再改变一个参数，比较下方的读数和真实图像。按「重置」恢复当前实验的初始条件。
3. 动画支持暂停和 0.5×、1×、2× 三档播放速度。第 2 章「水平动画」还可以直接拖动水平偏移。
4. 右上角切换「交互实验」「精华笔记」「示例源码」。点笔记中的源码链接直接看相应文件。示例源码下拉框还可选择共用的 C++、QML 和着色器文件。
5. 在同一章阅读笔记再返回，实验参数和进度保留。切换到另一章时，从该章的第一项实验开始。按 Esc 可以从笔记或源码回到实验，再按一次返回目录。

## 第一次上课可以这样做

| 章 | 先操作 | 再验证 | 阅读入口 |
|---|---|---|---|
| 02 | 中心点边长从 30 改到 60 | 只交一个点，覆盖面积约扩大到四倍 | [PipelineScene.cpp](Chapter02/PipelineScene.cpp) |
| 03 | 平移 2，旋转 90°，交换顺序 | 箭尖从 (2, 1) 变到 (0, 3) | [MathScene.cpp](Chapter03/MathScene.cpp) |
| 04 | 在「可见性」中切换提交顺序 | 开启深度测试后，近处物体应保持在前面 | [DataScene.cpp](Chapter04/DataScene.cpp) |
| 05 | 对照 0° 和 55° 倾斜的棋盘 | 观察屏幕线性插值在对角线处的折痕 | [TextureScene.cpp](Chapter05/TextureScene.cpp) |
| 06 | 暂停环面，切换索引缓冲 | 三角形数量和外观保持一致，顶点记录数改变 | [ModelScene.cpp](Chapter06/ModelScene.cpp) |
| 07 | 在「着色」中比较两侧，再切换细网格 | 观察逐顶点计算何时漏掉高光 | [LightingScene.cpp](Chapter07/LightingScene.cpp) |
| 08 | 先看光源深度图，再切换深度偏差和 PCF | 物体和地面分离时检查接触阴影 | [ShadowScene.cpp](Chapter08/ShadowScene.cpp) |
| 09 | 旋转相机，在天空和反光环面之间对照 | 同一张立方体贴图可以用不同方向采样 | [SkyScene.cpp](Chapter09/SkyScene.cpp) |
| 10 | 对比法线贴图和高度贴图 | 观察轮廓是否改变 | [DetailScene.cpp](Chapter10/DetailScene.cpp) |
| 11 | 在二次曲线上改变参数 t | 逐层插值得到的点始终在曲线上 | [BezierScene.cpp](Chapter11/BezierScene.cpp) |
| 12 | 固定外层级别，增大内层级别 | 数一数边界分段，检查与内部三角形的衔接 | [TessellationScene.cpp](Chapter12/TessellationScene.cpp) |
| 13 | 比较充气与逐面分离 | 同一网格按顶点法线和面法线位移的结果不同 | [GeometryScene.cpp](Chapter13/GeometryScene.cpp) |
| 14 | 交换两层半透明物体的顺序 | 查看混合后的重叠色，再观察程序材质 | [EffectsScene.cpp](Chapter14/EffectsScene.cpp) |
| 15 | 分别显示反射和折射纹理 | 降低视点再打开波浪，比较倒影与砖缝 | [WaterScene.cpp](Chapter15/WaterScene.cpp) |
| 16 | 在「玻璃折射」关闭菲涅耳，深度由 1 调到 2 | 光线越过玻璃的第二个界面后才能看到背景 | [TraceScene.cpp](Chapter16/TraceScene.cpp) |

## 观察硬件阶段

推荐使用桌面 OpenGL 4.3 或更高版本的驱动。画布顶端显示实际上下文版本，第 12、16 章还会标明当前运行路径。

| 章节 | 硬件阶段 | 兼容路径 |
|---|---|---|
| 12 | OpenGL 4.0 的细分控制、细分求值着色器 | 3.3 使用 CPU 生成网格，三角形连接方式可能不同 |
| 16 | OpenGL 4.3 的计算着色器写入图像，再通过屏障和全屏绘制显示 | 3.3 或 4.0 使用片段着色器执行相同的求交逻辑，工作组编号通过算术模拟 |

可在 PowerShell 中设置 `$env:LAB_COMPAT='1'` 后启动程序，主动对照两种实现。设置 `$env:LAB_COMPAT='0'` 后重新启动即可恢复自动选择。第 15 章使用两张离屏纹理、法线扰动和程序化焦散，适合分开观察各项效果。第 16 章通过显式栈逐次求交，最大次级深度为 5。

## 在 Windows 上构建

需要 Qt 6.5 或更高版本的 MinGW 套件、Qt Quick、Quick Controls、Qt OpenGL、Qt SVG 插件、CMake 3.21+、Ninja，以及支持桌面 OpenGL 3.3 Core 的驱动。测试另需 Qt Test。默认套件为 `C:\Qt\6.5.3\mingw_64`。

在本目录打开 PowerShell。首次从 Git 获取工程时需要构建，生成文件位于 Git 忽略的 `build-ascii` 和 `artifacts`。

```powershell
# 构建、部署并打开
powershell -NoProfile -ExecutionPolicy Bypass -File .\Run.ps1

# 只构建和部署，附加 CPU 几何测试与实际 OpenGL 界面测试
powershell -NoProfile -ExecutionPolicy Bypass -File .\Run.ps1 -BuildOnly -Test
```

- 切换本机套件可传 `-QtPrefix` 和 `-CompilerBin`，后者指向匹配版本的 MinGW 的 bin 目录。脚本从同一 Qt 根目录下的 Tools 查找 CMake 与 Ninja。
- [Run.ps1](Run.ps1) 临时将本目录映射到空闲的 `V:`，将中文目录下的笔记复制成 ASCII 资源名，最后撤销映射。重新部署前请先关闭正在使用这份文件的程序。
- [Deploy.ps1](Deploy.ps1) 复制 QML 模块、Windows 平台插件和 SVG 图像插件，再由 MinGW 的 objdump 读取依赖。这样也适用于本机无法自动发现平台插件的 windeployqt 版本。
- 如果 Qt 和编译工具已加入环境变量，也可用 Qt Creator 打开 [CMakeLists.txt](CMakeLists.txt)。保持案例与笔记的相对位置，或通过 `LAB_NOTES` 指定笔记目录。改动笔记或源码后重新构建，程序里的副本才会更新。

## 怎样读懂一帧

1. [Main.cpp](Main.cpp) 让 Qt Quick 使用桌面 OpenGL，并注册 C++ 类型。
2. [Course.qml](Ui/Course.qml) 根据章号和实验序号选择每章的 `Lessons.js`。其中的控件名与 C++ 中 `frame.value(...)` 的键一一对应。
3. [LabView.cpp](Core/LabView.cpp) 请求更新。[LabRenderer.cpp](Core/LabRenderer.cpp) 在同步阶段复制状态，在渲染阶段清屏、创建当章场景并调用 `draw`。
4. 先读每章的 `*Scene.cpp`，再对照着色器。第 2 章用 `gl_VertexID` 选顶点。后续网格实验可查阅 [Mesh.cpp](Core/Mesh.cpp) 的索引和实例化绘制。第 12、13、16 章还涉及 `.tesc`、`.tese`、`.geom`、`.comp` 和共用的 `.glsl` 文件。
5. 画面异常时，先看画布上的着色器日志。再检查 [Scene.cpp](Core/Scene.cpp) 的编译、链接流程和 [LabRenderer.cpp](Core/LabRenderer.cpp) 中的逐帧状态。

## 测试与适配范围

- [GeometryTest.cpp](Tests/GeometryTest.cpp) 验证极点、接缝、法线、绕序、晶体三组索引和非法输入。[LabTest.cpp](Tests/LabTest.cpp) 在带显示驱动的桌面中点击三组目录，检查 62 个场景的帧缓冲输出、动画暂停、重置、笔记和源码导航。日志在 `build-ascii/*Test.log`。测试前设置 `$env:LAB_CAPTURE='1'` 可以保留截图。
- 数学运算使用 Qt 向量与矩阵，窗口管理用 Qt Quick，纹理用 QImage。第 5 章的各向异性过滤取决于显卡扩展，可用性不足时沿用三线性过滤。
- 第 6 章的 [ObjReader.cpp](Chapter06/ObjReader.cpp) 演示正索引 `v/vt/vn` 三角面。内置 [Crystal.obj.txt](Chapter06/Crystal.obj.txt) 是文本 OBJ 示例，便于直接打开阅读。多边形、负索引及材质库超出这个教学解析器的范围。
