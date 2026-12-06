# Gaussian Splat Pruning

An opacity-based post-processing tool and evaluation of a trained 3D Gaussian Splatting scene. The original coursework used the [Graphdeco 3D Gaussian Splatting implementation](https://github.com/graphdeco-inria/gaussian-splatting) for training and rendering. The pruning workflow and comparison of thresholds are the project contribution.

## Run the pruning tool

```powershell
python -m pip install -r gaussian-pruning/requirements.txt
python gaussian-pruning/prune_ply.py point_cloud.ply pruned.ply --threshold 0.05
```

Provide a trained vertex-only, little-endian Gaussian PLY file from a compatible pipeline. The script preserves every property for each retained Gaussian. Leave out the output path to count survivors without writing a new PLY. The standalone filter uses NumPy and runs without CUDA. Use [graphdeco_prune.py](graphdeco_prune.py) inside a compatible Graphdeco checkout if you prefer the original model-directory workflow.

## Recorded results

The values below are from one scene in the Computer Graphics course. The vertex counts were checked again against the archived source PLY. PSNR, SSIM and GPU memory are the original course measurements.

| Threshold | Gaussians kept | Removed | GPU memory (MiB) | PSNR (dB) | SSIM |
| ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline | 1,065,944 | 0% | 5,344 | 24.376 | 0.858 |
| 0.01 | 909,988 | 14.63% | 4,178 | 25.116 | 0.862 |
| 0.05 | 733,509 | 31.19% | 3,980 | 24.428 | 0.858 |
| 0.10 | 646,743 | 39.33% | 3,778 | 22.754 | 0.846 |
| 0.20 | 556,136 | 47.83% | 3,766 | 21.030 | 0.823 |

In this scene, 0.05 reduced the splat count by about a third while keeping PSNR and SSIM near the baseline. The higher thresholds removed more detail and had lower image-quality scores. [Download the measurements as CSV](measurements.csv).

Read the [Graphdeco license](https://github.com/graphdeco-inria/gaussian-splatting/blob/main/LICENSE.md) before using its training or rendering code. The original report, third-party scene assets, and large point-cloud checkpoints are kept in the course archive.
