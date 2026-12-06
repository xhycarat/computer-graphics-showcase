# 3D 高斯点云裁剪

这个项目对训练好的 3D 高斯点云按不透明度进行过滤，并比较不同阈值下的点数与渲染质量。课程中用 [Graphdeco 的 3D Gaussian Splatting 实现](https://github.com/graphdeco-inria/gaussian-splatting)训练和渲染，项目工作集中在裁剪流程与阈值对比。

## 运行裁剪

```powershell
python -m pip install -r gaussian-pruning/requirements.txt
python gaussian-pruning/prune_ply.py point_cloud.ply pruned.ply --threshold 0.05
```

输入是兼容流程导出的二进制小端 PLY，包含顶点与不透明度字段。脚本保留每个入选高斯点的全部属性。省略输出路径时，只统计保留的点数。独立脚本使用 NumPy，可在没有 CUDA 的环境中运行。原模型目录流程见 [graphdeco_prune.py](graphdeco_prune.py)，它需要放在兼容的 Graphdeco 项目中运行。

## 课程实测

结果来自同一个课程场景。点数使用原始 PLY 重新核对，PSNR、SSIM 和显存用量来自课程记录。

| 阈值 | 保留点数 | 裁剪比例 | 显存（MiB） | PSNR（dB） | SSIM |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 基线 | 1,065,944 | 0% | 5,344 | 24.376 | 0.858 |
| 0.01 | 909,988 | 14.63% | 4,178 | 25.116 | 0.862 |
| 0.05 | 733,509 | 31.19% | 3,980 | 24.428 | 0.858 |
| 0.10 | 646,743 | 39.33% | 3,778 | 22.754 | 0.846 |
| 0.20 | 556,136 | 47.83% | 3,766 | 21.030 | 0.823 |

在这个场景里，0.05 阈值去除了约三分之一的高斯点，PSNR 和 SSIM 仍接近基线。更高的阈值去除了更多细节，两个质量指标也随之降低。[下载实测数据 CSV](measurements.csv)

使用上游训练和渲染代码前请查看 [Graphdeco 许可证](https://github.com/graphdeco-inria/gaussian-splatting/blob/main/LICENSE.md)。原始课程报告、第三方场景素材和大型点云模型存放在课程归档中。
