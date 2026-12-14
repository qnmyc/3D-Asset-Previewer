# 学习路线

目标是理解一个小型 OpenGL 渲染器，不必一次掌握所有导入和资源管理细节。

## 第一步：窗口

打开 `src/main.cpp`，先看标号 1–5 的注释。

- `glfwInit`：初始化窗口库。
- `glfwWindowHint`：告诉 GLFW 希望使用哪个版本的 OpenGL。
- `glfwCreateWindow`：创建窗口及其 OpenGL 上下文。
- `glfwMakeContextCurrent`：选择随后 OpenGL 调用使用的上下文。
- `glewInit`：加载 OpenGL 函数入口。
- `glfwPollEvents`：处理关闭窗口、鼠标、键盘和文件拖入事件。
- `glfwSwapBuffers`：把画好的后台缓冲交换到屏幕。
- `glfwDestroyWindow` / `glfwTerminate`：退出时释放窗口系统资源。

窗口创建不再藏在 Window 类的构造函数里。命令行解析和 screenshot 辅助函数可先略过。
GLFW 负责窗口与输入，OpenGL 负责绘图，GLEW 帮你调用 OpenGL 函数。

## 第二步：相机和模型变换

读 `Scene.h` 的 Camera 和 `surface.vert`。关注 model、view、projection 如何把模型顶点送到屏幕。
按右键观察、WASD 移动，按 R 复位。模型导入时会自动归一尺寸并放到地面上。

## 第三步：材质与光照

读 `surface.frag` 的 main。先理解基础颜色和法线，再看方向光。
按 1/2 比较 PBR 和 NPR。PBR 使用文件自带的 metallic/roughness；NPR 使用两档平涂、硬边高光和黑色描边。描边宽度由 outline.vert 中的 widthPixels 控制。
不要把显示转换、材质 AO 贴图和屏幕空间后处理混为一谈：这里没有 SSAO、TAA 或 Bloom。

## 第四步：投影

读 `Renderer.cpp` 的阴影和前向光照 pass 和 `surface.frag` 的 visibility。

1. 从灯光方向绘制一次，只保存最近深度。
2. 正常绘制时，把当前点变换到灯光坐标，比较深度。
3. 更远说明被遮挡，降低该灯的直接光贡献。
4. 小偏移防止误判自身；九次比较取平均即 3×3 PCF。

按 H 看投影开关，用方向键移动光照方向。阴影中的颜色仍可能有少量环境项和自发光。
PCF 只柔化边缘，不是基于面积光源的真实软阴影算法。

## 第五步：按需读辅助代码

Scene.cpp 负责 Assimp 导入、材质查找、内嵌/外部贴图。Graphics.cpp 负责上传顶点、贴图和编译 Shader。
这些文件仍有资源释放和导入错误处理，学习时可先把它们当作工具使用。
