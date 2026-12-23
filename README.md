# 静默阈值 · Quiet Threshold

一个使用 C++17、OpenGL 3.3 Core、GLAD、GLFW 和 GLM 制作的第一人称低恐走廊场景。

## 运行

Windows 用户可运行发布包中的 `QuietThreshold.exe`，请保留同目录的 `shaders` 文件夹。

- WASD 移动，鼠标环视。
- Esc 退出。
- 右上角显示俯视地图，标题栏显示 FPS 和相机坐标。

## 从源码构建

推荐安装 CMake 和支持 C++17 的编译器，例如 Visual Studio 2022。

```powershell
cmake -S . -B build-cmake
cmake --build build-cmake --config Release
./build-cmake/Release/QuietThreshold.exe
```

单配置生成器的程序位于 `build-cmake/QuietThreshold.exe`。构建后着色器会自动复制到程序目录。若使用 Windows 上的 MinGW-w64，也可以在已将 gcc 和 g++ 加入 PATH 的 PowerShell 中运行

```powershell
./build.ps1
./build/QuietThreshold.exe
```

仓库包含三个依赖压缩包。首次使用 CMake 时需要 Python 3，配置过程会自动解压到 vendor。也可先运行 `python prepare_deps.py` 手动准备依赖。

## 场景与实现

- 每次启动随机生成连通迷宫，加入额外通路和两个宽阔交汇区。
- 地面包含平地与缓坡，移动时根据地面高度调整相机，使用半径采样限制穿墙。
- 通过代码生成地面、墙体、天花板、灯具、门和标牌的三角形顶点。
- 着色器实时生成墙纸、地毯及天花板纹理，使用随距离衰减的点光源和指数雾。
- 使用暖色与冷绿色灯光、间歇分布的暗灯、封闭服务门和重复标牌营造安静的压迫感。灯光不会突然闪烁。

## 截图与文档

`captures/scene_1.png` 至 `scene_6.png` 为程序实际渲染画面。报告中的截图使用固定种子 73219，便于复现。普通启动仍使用随机种子。

```powershell
./build/QuietThreshold.exe --capture
```

该命令使用固定布局，生成六张 BMP 到 `captures`。截图前请在项目根目录运行程序。项目说明文档位于 `项目说明.docx`。

安装 Pillow 后可运行 `python convert_captures.py` 转换为 PNG。安装 python-docx 后可运行 `python make_report.py` 重新生成 Word 文档。

运行 `./build/QuietThreshold.exe --verify` 可验证 200 个随机布局的连通性、通路边界和坡度。

## 目录

- `main.cpp` 场景生成、渲染、相机、碰撞和地图
- `shaders/` 独立顶点与片元着色器
- `头文件/` 提供的 Camera 和 Shader 头文件
- `vendor/` 自动解压生成的 GLAD、GLFW 和 GLM 源码
- `captures/` 场景截图
