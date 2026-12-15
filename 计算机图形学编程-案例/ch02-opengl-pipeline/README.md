# 第 2 章 · OpenGL 图像管线

> 这里保留最初的独立示例。请从[图形学实验室](../GraphicsLab/README.md)进入第 2～16 章统一版，查看[改进的第 2 章源码](../GraphicsLab/Chapter02)与[精华笔记](../../计算机图形学编程-精华笔记/第02章-OpenGL图像管线.md)。

本案例对应《计算机图形学编程（使用 OpenGL 和 C++）（第 2 版）》正文第 5–21 页。C++ 调用 OpenGL 绘制，QML 提供场景切换和动画控制，GLSL 文件随应用打包。

## 在 Windows 上运行

在 PowerShell 中从仓库根目录进入案例目录，再运行构建脚本。

```powershell
cd .\计算机图形学编程-案例\ch02-opengl-pipeline
powershell -NoProfile -ExecutionPolicy Bypass -File .\run.ps1
```

脚本默认使用本机的 Qt 6.5.3 MinGW，通过临时盘符 `V:` 在中文工作区中构建，再把运行依赖放到 `build-ascii`。添加 `-BuildOnly` 可只构建并部署。完成后可双击 exe，也可以在案例目录通过 PowerShell 打开它。

```powershell
.\build-ascii\ch02_pipeline.exe
```

项目需要 Qt 6.5 或更新版本、Qt Quick、Qt Quick Controls、Qt OpenGL、CMake 3.21 或更新版本，以及支持桌面 OpenGL 3.3 的显卡驱动。使用不同的 Windows Qt MinGW 套件时，可以通过 `-QtPrefix` 指定套件目录，通过 `-CompilerBin` 指定匹配的 MinGW `bin` 目录。

## 对照教材

程序打开后先显示三角形。点选顶部的「红色清屏」即可从程序 2.1 开始。

| 场景 | 对照 | 观察 |
| --- | --- | --- |
| 红色清屏 | 程序 2.1 | `glClearColor` 与 `glClear` 将整个颜色缓冲区置为红色。 |
| 中心点 | 程序 2.2 | `GL_POINTS` 绘制一个点，顶点着色器将它放在裁剪空间中心。 |
| 片段着色 | 片段坐标扩展示例 | 使用同一个顶点着色器，将点放大，并用 `gl_FragCoord.x` 绘制双色条纹。 |
| 三角形 | 程序 2.5 | `GL_TRIANGLES` 组装三个顶点。顶点着色器按 `gl_VertexID` 取坐标。 |
| 水平动画 | 程序 2.6 | 同一个三角形按 `uniform offset` 左右移动。可暂停、拖动偏移滑块，再恢复播放。 |

程序 2.3 的错误检查和程序 2.4 的 GLSL 文件加载由绘制场景共用。窗口会显示 OpenGL 设备信息，以及加载、编译、链接或绘制失败时的诊断。

## 源码入口

- [main.cpp](src/main.cpp) 请求 OpenGL 3.3 Core 上下文，并为 Qt Quick 选择 OpenGL 后端。
- [PipelineView.cpp](src/PipelineView.cpp) 在 Qt Quick 渲染线程中加载着色器、绑定 VAO、提交绘制命令。顶点坐标直接在着色器中生成。
- [shaders](shaders) 包含绘点、三角形、纯色和条纹所用的四个 GLSL 文件。
- [Main.qml](qml/Main.qml) 提供场景说明与交互，并根据每帧经过的时间更新动画偏移。

本例用 Qt Quick 创建窗口和管理渲染循环，教材中的 OpenGL 绘制步骤保留在 C++ 和 GLSL 中。
