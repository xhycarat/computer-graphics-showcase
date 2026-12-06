# 第三方依赖与素材说明

- OpenGL 加载器由 [GLAD 0.1.36](https://github.com/Dav1dde/glad/tree/v0.1.36) 生成。仓库保留了[上游许可证](third_party/glad/LICENSE)以及头文件中的 Khronos 声明。
- 纹理由 [stb_image](https://github.com/nothings/stb/blob/master/stb_image.h) 加载。授权条款见[随仓库提供的头文件](third_party/stb/stb_image.h)。
- C++ 项目链接 GLFW、GLM、Assimp、FreeType 和 FreeGLUT。通过 vcpkg 安装时，各依赖分别遵循其许可证。
- 模型查看器的课程预览使用 Gerhald3D 的 Cottage Free 模型。仓库提供的棋盘纹理模型是独立制作的示例。
- 上游 [3D Gaussian Splatting 实现](https://github.com/graphdeco-inria/gaussian-splatting)由 Inria 和马克斯·普朗克信息学研究所开发。裁剪项目引用它及其[许可证](https://github.com/graphdeco-inria/gaussian-splatting/blob/main/LICENSE.md)。
