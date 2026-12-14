# 3D资产预览

> GitHub repository: 3D-Asset-Previewer. Internal CMake target: RasterLab.
>
> Build dependencies: clone https://github.com/DailySleepy/LearnOpenGL.git into a sibling folder named LearnOpenGL. For the default sample model and full verification, clone https://github.com/elijahjing/lightdigitalhuman.git into a sibling folder named lightdigitalhuman. Then run scripts/build.ps1 from this repository. You can load your own model with --model <path>. Windows x64, MSVC, CMake/Ninja and OpenGL 4.6 are required.

使用 GLFW + OpenGL，先生成阴影深度图，再从相机绘制模型。NPR 模式额外绘制黑色轮廓。

## 保留的功能

- GLFW 窗口、鼠标键盘输入；初始化和主循环直接写在 `src/main.cpp`。
- 基础 PBR：金属度/粗糙度工作流，GGX + Smith + Schlick，方向光直接光照。
- 基础 NPR：两档赛璐珞平涂、硬边高光和黑色描边，可与 PBR 切换。
- Assimp 导入静态 OBJ / glTF / GLB；读取文件中的材质参数和引用的贴图。
- glTF 基础颜色、法线、金属度/粗糙度组合纹理、AO、自发光；OBJ 的漫反射颜色/贴图等可识别属性。OBJ/MTL 不等同于完整 glTF PBR 材质。
- 基础自由相机；一盏可调方向光。
- Shadow Mapping 物体投影、自阴影，2048×2048 深度图，3×3 PCF。
- 自动将导入模型居中、落地并统一尺寸；附加一个简单地面用于接收投影。

已移除：ImGui 面板、材质球实验室、多点光/Clustered、延迟渲染/G-buffer、HDR 环境/IBL、SSAO、TAA、Bloom、屏幕空间描边、PCSS、调试视图和 GPU 计时。没有后处理 pass；片元 Shader 中保留固定的 Reinhard 映射和线性到 sRGB 转换，保证光照能正确显示。

NPR 使用基础色、顶点法线和自发光，忽略法线贴图与 AO，不自动解释 VRM/MToon 特殊材质。当前只处理静态不透明模型；透明/裁剪、骨骼动画和完整 glTF 扩展不在范围内。没有 IBL，因此金属不会出现环境反射；这与原版外观不同。

## 便携版

复制整个 `portable` 文件夹即可在支持 OpenGL 4.6 的 Windows x64 电脑上运行。双击 `RasterLab.exe` 默认打开旁边的 `Assets/DamagedHelmet/DamagedHelmet.glb`。按 Ctrl+O 或拖入模型切换资产。移动 OBJ 或 glTF 时保留配套材质、缓冲文件和贴图的相对路径。

从工作区运行 `.\RasterLab\scripts\build.ps1 -Portable` 生成 Release 便携版。首次构建通过 CMake 下载并校验 GLFW 3.4 和 Assimp 5.4.3，或使用放在 `build` 下的同版本源码包。Shader 内嵌，改动后需重新构建。运行 `RasterLab.exe --licenses` 可查看依赖声明。

打包脚本从相邻的 lightdigitalhuman、LearnOpenGL 和可选的 NormalRT 复制样例，不覆盖已有资产。跳过需要 Draco 的两个场景以及 nanosuit 的 Blender 工程，保留其 OBJ 版本。

## 开发版构建与运行

Visual Studio 2026 用户可以直接打开 `build/vs/RasterLab.slnx`，选择 **Debug / x64**，按 **F5** 调试。默认启动项目为 RasterLab；源码、头文件和 Shader 均已加入解决方案。这个入口与下方 Ninja 构建使用同一份源码，VS 输出程序位于 `build/vs/Debug/RasterLab.exe`。

首次获取项目、移动目录或删除 build 后，可以运行 `./RasterLab/scripts/generate-solution.ps1` 重新生成解决方案；加 `-Build` 会同时编译。解决方案由 CMake 生成，新增文件或修改依赖应编辑 `CMakeLists.txt`，不要只改生成的 `.vcxproj`。

从 `D:\_YEAR_3\Renderer` 的 PowerShell 执行：

```powershell
.\RasterLab\scripts\build.ps1
.\RasterLab\build\debug\RasterLab.exe
```

默认导入相邻参考项目的 DamagedHelmet.glb。也可以指定自己的模型：

```powershell
.\RasterLab\build\debug\RasterLab.exe --model "D:\models\example.glb"
.\RasterLab\build\debug\RasterLab.exe --model "D:\models\example.obj" --toon
```

按 `Ctrl+O` 可打开 Windows 文件选择框，筛选 OBJ / glTF / GLB；取消选择不会替换当前模型。也可将一个模型文件拖入窗口。GLB 可以内嵌贴图；glTF 的 `.bin` 和贴图、OBJ 的 `.mtl` 和贴图必须按原相对路径放好。程序读取文件自带材质，不需要手动在代码里配置每个材质。导入失败会保留原模型，并在窗口标题和控制台提示。

## 操作

| 按键 | 功能 |
|---|---|
| 右键按住 + 鼠标 | 旋转视角 |
| W / A / S / D | 前后左右移动 |
| Q / E | 下降 / 上升 |
| Shift | 加速移动 |
| R | 重置相机 |
| Ctrl+O | 打开模型文件选择框 |
| 1 / 2 | PBR / NPR |
| H | 开关物体投影 |
| 方向键 | 改变灯光方向 |
| - / = | 减小 / 增大灯光强度 |
| Esc | 退出 |

## 依赖

Windows x64、MSVC、Windows SDK、CMake/Ninja，以及支持 OpenGL 4.6 的显卡驱动。
沿用 `../LearnOpenGL/Dependence` 的 GLFW、GLEW、GLM、Assimp、stb。已移除 ImGui 编译依赖。
附带 Assimp 为 Debug DLL，目前只构建 Debug。程序仍通过构建时路径寻找 Shader 和默认模型，移动目录后需重新构建。

## 代码阅读

1. `src/main.cpp`：GLFW 初始化 → 创建窗口 → GLEW → 输入与渲染循环 → 释放窗口。
2. `src/Renderer.cpp`：阴影 pass 和模型绘制 pass。
3. `shaders/shadow.vert` / `shadow.frag`：只记录深度。
4. `shaders/surface.vert` / `surface.frag`：模型变换、材质贴图、PBR/NPR 和阴影比较。
5. `src/Scene.cpp`：模型和材质导入。
6. `src/Graphics.cpp`：Shader、纹理、网格的 OpenGL 资源管理。

更详细的入门顺序见 [学习路线](docs/LEARNING.md)，绘制流程见 [架构说明](docs/ARCHITECTURE.md)。

## 验证

```powershell
.\RasterLab\scripts\verify.ps1
```

使用实际 GPU，验证 GLB 内嵌材质、OBJ 外部材质、PBR/NPR、阴影开关、灯光强度和不同窗口尺寸。截图放在 `captures/basic`。旧版 `captures` 根目录截图不是当前版本效果。

命令行验证选项：`--hidden --frames 3 --capture <file.png>`、`--width`、`--height`、`--no-shadows`、`--light-scale 0..5`。`--hidden` 和 `--capture` 要与正数 `--frames` 一起使用。

精简前源码备份位于上一级的 `archives/RasterLab-before-simplification.zip`。参考工程未修改。

2026-11-28 本机验证：MSVC Debug 构建通过；RTX 4090 Laptop 实际渲染八组场景全部成功，OpenGL 错误为 0。PBR/NPR 对照、两种模式下阴影开关、灯光强度对照均产生预期像素变化；GLB 内嵌贴图与 OBJ 外部贴图截图已人工查看。另验证了 641×479 尺寸和无效模型报错。交互拖放、鼠标移动与最小化尚未做自动 UI 验证。
