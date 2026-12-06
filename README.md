# 计算机图形学作品集

四个来自计算机图形学课程的项目，涵盖 OpenGL 实时渲染、四元数动画、CPU 光线追踪和 3D 高斯点云裁剪。前三个项目可独立构建运行，第四个附有裁剪工具和课程实测数据。

| [OpenGL 模型查看器](mesh-viewer/) | [四元数路径动画](motion-paths/) |
| --- | --- |
| ![OpenGL 查看器中的小屋模型](docs/media/mesh-viewer.jpg) | ![立方体与关键帧路径](docs/media/motion-paths.jpg) |
| 使用 Assimp 导入网格，用鼠标和键盘查看模型并调整位姿。 | 在五种运动路径中比较球面线性插值与归一化线性插值。 |
| **[CPU 光线追踪](cpu-ray-tracer/)** | **[3D 高斯点云裁剪](gaussian-pruning/)** |
| ![带阴影与地面反射的光线追踪图像](docs/media/cpu-ray-tracer.png) | ![不同不透明度阈值对应的高斯点数量](docs/media/gaussian-count.png) |
| 在球体和平面场景中实现阴影、镜面高光和递归反射。 | 按不透明度过滤训练后的高斯点。课程场景中，阈值 0.05 去除了 31.19% 的高斯点。 |

## 在 Windows 上构建

使用 Visual Studio 2022 的「使用 C++ 的桌面开发」工作负载、CMake 3.21 或更新版本和 [vcpkg](https://learn.microsoft.com/en-us/vcpkg/get_started/get-started?pivots=shell-powershell)。将 `VCPKG_ROOT` 指向已经初始化的 vcpkg 目录，CMake 会通过工具链读取并安装仓库声明的依赖。

```powershell
cmake -S . -B build -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release

.\build\Release\mesh_viewer.exe
.\build\Release\motion_paths.exe
.\build\Release\cpu_ray_tracer.exe
```

模型查看器默认打开随仓库提供的纹理示例，也可以在命令行传入自己的 OBJ 文件。光线追踪器支持离屏输出 PPM 图像。

```powershell
.\build\Release\cpu_ray_tracer.exe --render-ppm scene.ppm
```

[高斯点云裁剪](gaussian-pruning/)使用独立的 Python 流程。依赖与预览素材来源见[第三方说明](THIRD_PARTY_NOTICES.md)。
