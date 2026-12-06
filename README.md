# Computer Graphics Showcase

A portfolio of four projects developed for a **Computer Graphics** course. It covers interactive OpenGL rendering, quaternion animation, CPU ray tracing, and a quantitative study of Gaussian splat pruning.

计算机图形学课程作品集。前三个子项目可以独立构建运行，第四个子项目包含可独立运行的裁剪工具和实测结果。

| [OpenGL Mesh Viewer](mesh-viewer/) | [Quaternion Motion Paths](motion-paths/) |
| --- | --- |
| ![Interactive OpenGL mesh viewer displaying a cottage model](docs/media/mesh-viewer.jpg) | ![Color-coded cube and keyframe guides in the quaternion motion viewer](docs/media/motion-paths.jpg) |
| Import a mesh with Assimp, examine it with an orbit camera, and manipulate its transform. | Compare spherical and normalized linear quaternion interpolation over five motion paths. |
| **[CPU Ray Tracer](cpu-ray-tracer/)** | **[Gaussian Splat Pruning](gaussian-pruning/)** |
| ![CPU-rendered spheres with shadows and floor reflections](docs/media/cpu-ray-tracer.png) | ![Measured fall in Gaussian count at increasing opacity thresholds](docs/media/gaussian-count.png) |
| Render analytic geometry with shadows, specular highlights, and recursive reflections. | Filter trained splats by opacity and examine the size–quality trade-off. A threshold of 0.05 removed 31.19% of the splats in the recorded scene. |

## Run the C++ demos

The Windows build uses Visual Studio 2022 with Desktop development with C++, CMake 3.21 or newer, and [vcpkg](https://learn.microsoft.com/en-us/vcpkg/get_started/get-started?pivots=shell-powershell). Set `VCPKG_ROOT` to a bootstrapped vcpkg directory. CMake installs the manifest dependencies through the vcpkg toolchain.

```powershell
cmake -S . -B build -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release

.\build\Release\mesh_viewer.exe
.\build\Release\motion_paths.exe
.\build\Release\cpu_ray_tracer.exe
```

The mesh viewer starts with a small included textured model. Pass an OBJ path to view a different model. The ray tracer can also export a frame without opening a window.

```powershell
.\build\Release\cpu_ray_tracer.exe --render-ppm scene.ppm
```

[Gaussian Splat Pruning](gaussian-pruning/) has a separate Python workflow. See the [third-party notices](THIRD_PARTY_NOTICES.md) for dependency and preview credits.
