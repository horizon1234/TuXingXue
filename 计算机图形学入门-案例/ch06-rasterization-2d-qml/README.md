# 第 6～8 章：二维光栅化实验室

这是一个独立的 Qt/C++、QML 教学工程，对应《计算机图形学入门：3D 渲染指南》第二部分的起点。它不依赖 `ch02-basic-raytracing-qml`，也不需要 Qt Quick 3D。

## 配套精华笔记

- [第 6 章：直线](../../计算机图形学入门-精华笔记/第06章-直线.md)
- [第 7 章：填充三角形](../../计算机图形学入门-精华笔记/第07章-填充三角形.md)
- [第 8 章：着色三角形](../../计算机图形学入门-精华笔记/第08章-着色三角形.md)

笔记包含推导、图解、手算例子、代码对应、易错点、复习卡与自测题。

## 三个模式

| 模式 | 对应内容 | 每一步的含义 |
|---|---|---|
| 第 6 章 · 直线 | 根据主轴选择 X/Y，使用 `Interpolate` 求另一坐标 | 绘制一个像素 |
| 第 7 章 · 填充三角形 | 按 Y 排序，沿边求交点，再逐行填充 | 绘制一条扫描线 |
| 第 8 章 · 着色三角形 | 沿边插值强度 h，再沿扫描线插值 h | 绘制一条具有亮度渐变的扫描线 |

第 8 章中的 h 由用户指定，不涉及光源、法线或第 13 章的光照计算。h=0 表示黑色，h=1 表示原始基色。

## 构建和运行

要求 Windows、Qt 6.5+ MinGW 套件（Quick、Quick Controls）、匹配的 MinGW、CMake 3.21+ 和 Ninja。

```powershell
cd .\计算机图形学入门-案例\ch06-rasterization-2d-qml
powershell -NoProfile -ExecutionPolicy Bypass -File .\run.ps1
```

也可以分开构建、运行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
.\build-ascii\ch06_rasterization.exe
```

`build.ps1` 默认使用 Release，临时映射 `S:` 避开 Windows Qt 工具对中文路径的限制，完成后解除映射。构建结果仍在本工程的 `build-ascii` 中。请确保 `S:` 空闲。

脚本自动识别当前机器的 `C:\Qt\6.5.3\mingw_64` 或原机器的 `D:\Qt\6.9.3\mingw_64`。其他安装路径可显式传入：

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1 `
  -QtPrefix C:\Qt\6.8.3\mingw_64 `
  -CompilerBin C:\Qt\Tools\mingw1310_64\bin `
  -CMake C:\Qt\Tools\CMake_64\bin\cmake.exe `
  -Ninja C:\Qt\Tools\Ninja\ninja.exe
```

构建脚本会运行两组 CTest 测试，并部署运行所需的 Qt/QML 和 MinGW DLL。部署只写入生成目录，之后可直接运行 exe。部署逻辑在 `deploy.ps1` 中：保留 QtQuick/QtQml 模块目录，用 MinGW `objdump` 递归检查 DLL 依赖，并复制 Windows 平台插件；不依赖本机 `windeployqt` 的插件自动识别。

已有运行依赖时，可以用 `-SkipDeploy` 加快增量构建。需要 Debug 时使用 `-Configuration Debug -SkipDeploy`，并在对应 Qt 环境中运行。

如果 MinGW 的 make 已在 PATH 中，也可以执行 `mingw32-make build`、`mingw32-make run` 或 `mingw32-make test`。`run.ps1` 重建前会关闭本 demo 的旧进程。

## 交互

- 顶部切换三个章节模式、选择几何预设或重置顶点。切换模式保留当前顶点；预设会设置新的顶点并显示完整结果。
- 鼠标左键拖动圆点，修改整数坐标；右侧选择顶点后，可直接编辑 X/Y。坐标范围为 `-64..63`。
- 点选画布中的顶点后，用方向键移动 1 像素，Shift + 方向键移动 8 像素，空格播放/暂停。
- 第 8 章通过强度滑块设置选中顶点的 h。
- 滚轮缩放，右键或中键拖动平移，“适应”恢复完整视图。图像使用最近邻显示，避免放大时把像素边界抹平。
- 放大镜显示指针附近的 `13×13` 个像素；指针移出画布时跟随选中顶点。橙框标出中心像素，画布底部显示该像素的 RGB。
- “回到起点”清空彩色像素；“下一步”绘制一个像素或一条扫描线；也可拖动步骤滑块、连续播放或显示全部。
- 修改顶点会暂停播放。完整视图保持完整；步骤视图尽量保留当前步骤数。

画布虚线、坐标轴、圆点、扫描线提示和放大镜橙框均为教学覆盖层，不参与像素算法。

## 算法约定与边界情况

- C++ 画布是 `128×128` 的 `QImage`，中心附近的整数坐标为像素中心，X 向右、Y 向上。
- 图像列号为 `x+64`，行号为 `63-y`。画布有偶数个像素，因此整数坐标范围不对称。
- 直线沿绝对变化较大的轴取样，包含两个端点；另一坐标四舍五入。重合端点只生成一个像素。
- 三角形沿边计算浮点交点，扫描线覆盖 `ceil(x左)..floor(x右)` 中的整数像素中心。使用微小容差稳定整数边界；没有提前把交点取整。该约定保留了书中的扫描线思路，也便于用独立的重心坐标算法检验结果。
- 顶点排序时坐标和强度一起移动，扫描线左右端点的属性也保持配对。
- 平顶、平底三角形无需单独分支；两段短边在中间顶点处去重。
- 共线或重合的三角形面积为零，本 demo 降级为线段；渐变使用排序后的线段两端强度，中间共线顶点的强度不参与。界面会明确说明这一情况。
- 本例用于单个图元教学，没有实现多三角形共边的 top-left 规则、抗锯齿、透视投影或深度缓冲。

## 代码对应

```text
src/rasterizer.*        Interpolate、直线、三角形覆盖、强度插值、逐像素写图
src/rastercontroller.*  顶点、预设、步骤状态、播放定时器
src/rastercanvas.*      最近邻显示、网格、拖动、缩放、像素放大镜
src/main.cpp           QML 注册、程序入口、截图参数
qml/Main.qml           章节切换、参数面板、播放控件
tests/                 算法与控制器验证
```

`Rasterizer` 不调用 `QPainter::drawLine` 或三角形填充 API。`RasterCanvas` 中的 QPainter 只显示计算好的图像和教学标记。

## 截图与验证

```powershell
# 完整直线
.\build-ascii\ch06_rasterization.exe --mode 0 --screenshot artifacts\line.png
# 第 7 章：第 38 条扫描线
.\build-ascii\ch06_rasterization.exe --mode 1 --step 38 --screenshot artifacts\scanline.png
# 第 8 章：完整渐变
.\build-ascii\ch06_rasterization.exe --mode 2 --screenshot artifacts\gradient.png
# 平顶预设、空白画布或放大视图
.\build-ascii\ch06_rasterization.exe --mode 2 --preset 1 --step 0 --zoom 2 --screenshot artifacts\start.png
# 最小支持窗口
.\build-ascii\ch06_rasterization.exe --mode 2 --size 1100x720 --screenshot artifacts\compact.png
```

参数 `--mode` 为 `0..2`，`--preset` 为 `0..5`，`--step` 为 `0..当前总步数`，`--zoom` 为 `1..6`。截图保存后自动退出；参数无效时以状态码 2 退出。

算法测试覆盖直线八方向、端点反转、平顶/平底、共线/重合、渐变插值、顶点排列、分步输出和画布边界。三角形覆盖与强度使用独立的重心坐标公式进行检验。控制器测试覆盖选择、编辑、预设、步进和播放自动结束。
