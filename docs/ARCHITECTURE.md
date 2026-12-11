# 简化后的渲染架构

GLFW 创建 OpenGL 4.6 上下文；GLEW 加载函数。应用层直接管理窗口生命周期，Scene/Renderer 等 GPU 对象在窗口销毁前释放。

## 数据流

模型文件 → Assimp → 顶点/索引 + 文件自带材质 → GPU 网格和纹理。

模型使用静态节点预变换，居中并统一为最大边长 6，最低点放在 y=0。附加地面用于观察投影。
标准 glTF 金属度/粗糙度贴图按 G/B 通道读取，颜色与自发光贴图使用 sRGB 纹理，其他贴图按线性数据读取。
导入成功后才替换当前场景；失败时保留原场景。

## 每帧两遍绘制

1. **阴影 pass**：方向光正交相机，2048² 深度纹理。只绘制深度，无颜色附件。Polygon offset 与接收端 bias 降低自遮挡条纹。
2. **前向光照 pass**：直接绘制到默认 framebuffer。逐物体绑定材质，片元 Shader 计算 PBR 或 NPR、采样阴影深度，并完成固定显示转换。

相机透视范围为 0.1–100。阴影覆盖归一化模型及地面附近的固定区域；灯光投影盒为 ±14、深度 0.1–50，超出区域的片元不加阴影。
PCF 使用九个邻近纹素的深度比较均值，没有 PCSS、多级阴影图或点光阴影。

## 光照

仅一盏方向光。PBR 为 GGX 分布、相关 Smith 可见性、Schlick Fresnel、金属度控制漫反射与镜面反射。
NPR 为三档明暗、固定暗部颜色和阈值高光，不含描边或完整 MToon。
保留小常量环境项与材质自发光；没有环境贴图和 IBL。
显示转换直接写在 surface.frag：Reinhard 压缩 + 线性到 sRGB，仅执行一次。

## 文件

- main.cpp：窗口、输入、文件拖入、主循环、有限帧截图验证入口。
- Scene.h/cpp：相机、材质、对象、模型导入。
- Graphics.h/cpp：Shader、Texture、Mesh 三种基础 GPU 资源。
- Renderer.h/cpp：设置、一张阴影深度纹理、两个绘制 pass。
- shaders：仅 shadow.vert/frag 与 surface.vert/frag 四个文件。

不再分配 G-buffer、历史帧、HDR 中间图或多灯缓冲，也不编译 Compute Shader 或 ImGui。
