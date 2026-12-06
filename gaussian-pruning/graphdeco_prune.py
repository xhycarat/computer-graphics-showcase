import torch
import os
import shutil
from scene.gaussian_model import GaussianModel
from argparse import ArgumentParser

def prune_by_opacity(model_path, threshold):
    # 1. 初始化并加载模型
    gaussians = GaussianModel(sh_degree=3)
    ply_path = os.path.join(model_path, "point_cloud", "iteration_30000", "point_cloud.ply")
    
    if not os.path.exists(ply_path):
        print(f"找不到模型文件: {ply_path}")
        return

    gaussians.load_ply(ply_path)
    
    # 2. 获取原始数据
    old_count = gaussians.get_xyz.shape[0]
    # get_opacity 已经是经过 sigmoid 后的 0-1 值
    opacities = gaussians.get_opacity
    
    # 3. 创建掩码
    mask = (opacities > threshold).squeeze()
    
    # 4. 手动修剪所有核心张量（绕过官方 prune_points 的报错）
    gaussians._xyz = gaussians._xyz[mask]
    gaussians._features_dc = gaussians._features_dc[mask]
    gaussians._features_rest = gaussians._features_rest[mask]
    gaussians._opacity = gaussians._opacity[mask]
    gaussians._scaling = gaussians._scaling[mask]
    gaussians._rotation = gaussians._rotation[mask]
    
    new_count = gaussians._xyz.shape[0]
    
    print(f"\n--- 剪枝结果 (阈值: {threshold}) ---")
    print(f"原始高斯点数量: {old_count}")
    print(f"剪枝后剩余数量: {new_count}")
    print(f"剔除百分比: {(old_count - new_count) / old_count * 100:.2f}%")

    # 5. 保存新模型
    output_dir = f"{model_path}_pruned_{threshold}"
    pc_save_dir = os.path.join(output_dir, "point_cloud", "iteration_30000")
    os.makedirs(pc_save_dir, exist_ok=True)
    gaussians.save_ply(os.path.join(pc_save_dir, "point_cloud.ply"))
    
    # 复制配置文件
    cfg_src = os.path.join(model_path, "cfg_args")
    cfg_dst = os.path.join(output_dir, "cfg_args")
    if os.path.isfile(cfg_src):
        shutil.copy2(cfg_src, cfg_dst)
    elif os.path.isdir(cfg_src):
        shutil.copytree(cfg_src, cfg_dst, dirs_exist_ok=True)
    print(f"剪枝模型已存至: {output_dir}\n")

if __name__ == "__main__":
    parser = ArgumentParser()
    parser.add_argument("--model_path", "-m", required=True)
    parser.add_argument("--threshold", "-t", type=float, default=0.01)
    args = parser.parse_args()
    prune_by_opacity(args.model_path, args.threshold)
