# 第 9～14 章：软件渲染实验室

这是《计算机图形学入门：3D 渲染指南》光栅化部分的独立 C++17＋Qt/QML 工程。C++ 自己执行几何变换、裁剪、像素覆盖、深度测试、光照和纹理采样，输出 `QImage`；Qt Quick/Controls 负责参数与图像展示。

工程不依赖原有 ch02。第 15 章的[扩展效果实验室](../ch15-rasterization-effects/README.md)复用本目录的核心及界面源码，但单独构建为另一个程序。

## 章节与实现

| `--stage` | 章节 | 可观察内容 | 核心代码 |
|---:|---|---|---|
| 0 | 9：透视投影 | 单个立方体线框、近大远小、投影距离、正交对照 | `toCamera`、`project` |
| 1 | 10：场景的描述和渲染 | 多实例、局部旋转/缩放与世界平移、相机环绕、模型矩阵 | `Mesh`、`Instance`、`flatten` |
| 2 | 11：裁剪 | 穿过近面的立方体、近面距离、六平面裁剪开关 | `clipPolygon`、`clipAttributes`、`render` |
| 3 | 12：移除隐藏表面 | 相交图元、逆深度缓冲、背面剔除、反转绘制顺序 | `rasterTriangle`、`depthImage` |
| 4 | 13：着色 | Flat / Gouraud / Phong、球面平滑、高光、移动点光源 | `Shading`、`lighting` |
| 5 | 14：纹理 | 程序棋盘、仿射/透视 UV、最近邻/双线性/Mipmap/三线性 | `texturePyramid`、`sampleLevel`、`sampleTexture` |

前 3 个模式显示三角形线框，后 3 个模式显示填充表面。立方体每面有两个三角形，线框中的对角线来自网格拓扑。

场景编号独立于章节：`--preset 0` 多物体，`1` 相交薄板，`2` 穿越近面，`3` 棋盘远景。切换章节会选择合适预设；第 9 章仅取其中一个立方体。第 11 章还会设定较近的相机和 `near=1.2`，便于直接观察裁剪。

## 构建与运行

需要 Windows、Qt 6.5 或更新版本的 **MinGW 64-bit kit**，包含 Qt Quick 和 Quick Controls 2；另需匹配的 MinGW、CMake 3.21+、Ninja。默认脚本查找 `C:\Qt\6.5.3\mingw_64` 或 `D:\Qt\6.9.3\mingw_64`，工具位于同一 Qt 安装根目录的 `Tools` 下。

在本目录执行：

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
powershell -ExecutionPolicy Bypass -File .\run.ps1 -NoBuild
```

`build.ps1` 默认构建 Release、部署 Qt 运行库并执行 CTest。`run.ps1` 不带 `-NoBuild` 时会先重建。输出为 `build-ascii\ch09_renderer.exe`。

为兼容本地工具链对中文路径的处理，脚本将**本工程目录本身**临时映射到 `T:`，在 `T:\build-ascii` 构建，完成后移除映射。构建前应保证 `T:` 空闲；实际文件仍保存在本目录的 `build-ascii` 下。

其他安装位置可显式指定：

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1 `
  -QtPrefix C:\Qt\6.5.3\mingw_64 `
  -CompilerBin C:\Qt\Tools\mingw1120_64\bin
```

还支持 `-CMake`、`-Ninja`、`-Configuration Debug`、`-SkipDeploy`。Debug 部署不在脚本支持范围内，调试构建需加 `-SkipDeploy` 并使用对应 Qt 环境。

若 `mingw32-make` 已在 PATH，可用同目录的 Makefile：

```powershell
mingw32-make build
mingw32-make run
mingw32-make test
```

## 交互与实验

- 左键拖动画布：改变非地面模型各自的 Y 旋转；右键拖动：环绕相机；滚轮：改变相机距离。
- 参数控制作用于所有非地面实例；它们各自绕局部原点旋转，地面保持不动。单独控制某个实例可修改 `demoScene` 或控制器中的 `Instance` 数据。
- “展开全部变换参数”显示平移、缩放、相机角度等完整参数。正交对照默认在第 9 章显示，其他章节可展开后使用；“正交高度”是视口的垂直跨度。
- 第 12 章关闭深度测试后切换“反转顺序”，可看到覆盖错误；重新开启深度测试后，非共面不透明表面的遮挡应保持稳定。
- 第 14 章用“透视校正 UV”和过滤下拉框分别观察插值、纹素重建和缩小预过滤；改变相机俯仰可调整观察地面的倾斜角度。
- “观察中间图”或左上角缩略图可将深度诊断图切换到主画布。深度预览按当前可见深度范围映射，亮色较近；背景没有表面。
- 指针移到相机图像上可读取 RGB、物体 ID 和相机 Z。矩阵面板固定显示 ID 1 的模型矩阵。右侧面板可滚动，“重置本章”恢复当前章节的实验参数。

## 命令行

布尔参数使用空格加 `0` 或 `1`；`--diagnostic` 单独使用。完整列表可运行 `ch09_renderer.exe --help`。

```powershell
.\build-ascii\ch09_renderer.exe --stage 2 --near 1.2 --clip 1
.\build-ascii\ch09_renderer.exe --stage 3 --depth 0 --reverse 1
.\build-ascii\ch09_renderer.exe --stage 0 --orthographic 1 --ortho-size 12
.\build-ascii\ch09_renderer.exe --stage 4 --shading 2 --light-x -3 --light-y 6
.\build-ascii\ch09_renderer.exe --stage 5 --filter 3 --perspective 1
.\build-ascii\ch09_renderer.exe --stage 3 --diagnostic --screenshot artifacts\depth.png
```

| 参数 | 取值 |
|---|---|
| `--stage`、`--preset` | 0～5；0～3 |
| `--angle`、`--yaw`、`--elevation` | -180～180°；-180～180°；-45～75° |
| `--distance`、`--projection`、`--near` | 2～18；0.45～2.5；0.1～4 |
| `--model-z` | -5～5，非地面模型的 Z 偏移 |
| `--orthographic`、`--ortho-size` | 0/1；4～24，正交视口高度 |
| `--depth`、`--cull`、`--clip`、`--reverse` | 0/1 |
| `--shading` | 0 Flat，1 Gouraud，2 Phong；用于第 13 章 |
| `--perspective`、`--filter` | UV 校正 0/1；0 最近邻、1 双线性、2 最近 Mip 等级、3 三线性 |
| `--light-x`、`--light-y` | -8～8；1～10；光源 Z 固定为 -2 |
| `--resolution`、`--size` | 内部图像边长 180～640；窗口如 `1320x850`，最小 `1100x740` |
| `--diagnostic`、`--screenshot` | 主画布显示中间图；保存窗口截图后退出 |

共享入口还识别第 15 章的 `--enabled`、`--strength`、`--bias`、`--pcf`；它们只对扩展效果程序生效。

## 代码阅读与数学约定

```text
src/softwarerenderer.h/.cpp  网格、实例、相机、裁剪、覆盖、深度、光照、纹理
src/labcontroller.h/.cpp    章节参数、场景选择、图像发布、像素与矩阵检查
src/main.cpp               QML 启动、命令行、截图
qml/Main.qml               共用实验界面
tests/renderer_tests.cpp   几何与图像不变量测试
```

相机朝局部 `+Z`，`R=normalize(Up×F)`、`U=F×R`；图像原点在左上，Y 向下。列向量模型变换为 `T·Rz·Ry·Rx·S`，法线使用逆转置后归一化。透视视口高度为 2、宽度为 `2×aspect`；正交视口高度为 `orthoSize`。

三角形先在相机空间通过近、远、左、右、上、下六个半空间，再投影。交点同步插值世界位置、法线、UV、顶点强度。填充使用像素中心 `(x+0.5,y+0.5)` 的重心坐标；透视模式线性插值 `1/z`，正交模式线性插值 Z 后取倒数。`Result::inverseDepth` 始终保存 `1/相机Z`，无表面为 0；`objectIds` 无表面为 -1，地面为 0。

UV 校正开关只改变 UV 插值；世界位置和法线始终按当前投影正确插值。Mipmap 由 256×256 程序棋盘逐级 2×2 平均生成，LOD 来自 UV 对屏幕坐标的导数；“Mipmap”选最近一级并在级内双线性采样，三线性再融合相邻两级。

## 实现边界与验证

- 当前覆盖采用带微小浮点容差的闭边重心判断，**没有实现 top-left 半开边规则**。共享边可能产生重复候选片元；深度测试处理可见性，相等深度的共面颜色仍可能受提交顺序影响。
- 关闭裁剪会关闭全部六个平面；为防无效透视，仍会丢弃含 `z≤1e-6` 顶点的整个三角形，并限制像素循环边界。此安全分支不能替代正确裁剪。
- 线框只对边缘像素写深度，没有额外的隐藏线面深度预遍历。裁剪不会自动给实体截面封口。
- 使用单线程 CPU、浮点深度和简化局部光照；未实现透明混合、MSAA、各向异性过滤、外部纹理/模型加载或完整色彩管理。
- 统计中的“写入像素”包含覆盖写入次数，并非不同像素的数量；“裁剪后”是背面剔除与裁剪之后生成的三角形数量。

自动测试覆盖投影比例、相机轴、变换顺序、法线与网格朝向、裁剪交点属性、遮挡顺序不变性、正交深度、透视 UV 的解析平面关系、过滤差异及片元 TBN。构建脚本会运行这些测试。

配套笔记：[第 9 章](../../计算机图形学入门-精华笔记/第09章-透视投影.md) · [第 10 章](../../计算机图形学入门-精华笔记/第10章-场景的描述和渲染.md) · [第 11 章](../../计算机图形学入门-精华笔记/第11章-裁剪.md) · [第 12 章](../../计算机图形学入门-精华笔记/第12章-移除隐藏表面.md) · [第 13 章](../../计算机图形学入门-精华笔记/第13章-着色.md) · [第 14 章](../../计算机图形学入门-精华笔记/第14章-纹理.md)。
