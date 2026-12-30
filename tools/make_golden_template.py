#!/usr/bin/env python3
"""生成 CARLA 车辆黄金模板目录（_Template）。

用法（在仓库根执行，建议使用 .venv 的 python）：

    # 自动从 configs/settings.json 的 golden_template_dir 推导 Vehicles 目录
    python tools/make_golden_template.py --source Tesla

    # 显式指定 Vehicles 目录 + 先预览不改动
    python tools/make_golden_template.py ^
        --vehicles-dir "D:/CarlaSource/Unreal/CarlaUE4/Content/Carla/Blueprints/Vehicles" ^
        --source Tesla --dry-run

    # 目标已存在时重建
    python tools/make_golden_template.py --source Mercedes --force

行为：
    1. 将 <Vehicles>/<source> 整套资产复制到 <Vehicles>/_Template（默认名）；
    2. 按插件（VehicleBlueprintAssembler.cpp）的资产识别规则成对重命名
       .uasset / .uexp：
           BP_*                       -> BP_Template（主车辆蓝图）
           *AnimBP*                   -> AnimBP_Template
           *FrontWheel* / *_FLW      -> Template_FrontWheel / Template_FrontWheel_L
           *FrontWheel* / *_FRW      -> Template_FrontWheel / Template_FrontWheel_R
           *RearWheel*  / *_RLW      -> Template_RearWheel / Template_RearWheel_L
           *RearWheel*  / *_RRW      -> Template_RearWheel / Template_RearWheel_R
       其余资产保持原名并提示；
    3. 打印改名映射，并用 carla_asset.checksum.template_checksum 计算目录指纹
       （与 UE 侧 TemplateHashGuard 同算法），供写入 Manifest 的
       golden_template_checksum。

注意：
    - 本脚本是文件级复制/改名，不会改写 .uasset/.uexp 内部二进制引用。
      完成后请在 UE 编辑器中打开 CARLA 工程，确认 _Template 内蓝图可编译、
      引用正确（网格/物理/动画/车轮蓝图）并保存；若编辑器提示引用仍指向原车型
      目录或资产名异常，请在该目录用编辑器重新保存/修复重定向器。
    - _Template 构建期只读：生成后不要再增删/改名其中任何文件（含 .uexp），
      否则指纹变化会导致 build-vehicle 报 TPL_HASH_MISMATCH（退出码 3）；
      确属合法变更时重新运行本脚本或重算指纹并更新全部车辆 Manifest。
"""

from __future__ import annotations

import argparse
import json
import re
import shutil
import sys
from pathlib import Path
from typing import List, Optional, Tuple

REPO_ROOT = Path(__file__).resolve().parent.parent
JUNK_FILES = {".ds_store", "thumbs.db", "desktop.ini"}


def _has_token(low: str, token: str) -> bool:
    """按 `_`/`-` 分隔的独立片段匹配（如 BP_Tesla_FLW 命中 flw）。"""
    return re.search(rf"(^|[_\-]){re.escape(token)}($|[_\-])", low) is not None


def classify(stem: str) -> Tuple[Optional[str], Optional[str]]:
    """按插件识别规则返回 (类别, 新资产名)；未匹配返回 (None, None)。

    车轮蓝图同时兼容全称（*FrontWheel* / *RearWheel*）与 CARLA 官方常见的
    FLW/FRW/RLW/RRW 缩写（左右独立蓝图时分别映射为 *_L / *_R）。
    """
    low = stem.lower()
    if "animbp" in low:
        return "anim_bp", "AnimBP_Template"
    if "frontwheel" in low or _has_token(low, "flw") or _has_token(low, "frw"):
        if _has_token(low, "flw"):
            return "front_wheel", "Template_FrontWheel_L"
        if _has_token(low, "frw"):
            return "front_wheel", "Template_FrontWheel_R"
        return "front_wheel", "Template_FrontWheel"
    if "rearwheel" in low or _has_token(low, "rlw") or _has_token(low, "rrw"):
        if _has_token(low, "rlw"):
            return "rear_wheel", "Template_RearWheel_L"
        if _has_token(low, "rrw"):
            return "rear_wheel", "Template_RearWheel_R"
        return "rear_wheel", "Template_RearWheel"
    if low.startswith("bp_"):
        return "vehicle_bp", "BP_Template"
    return None, None


def derive_from_settings(settings_path: Path) -> Tuple[Optional[Path], Optional[Path]]:
    """从 configs/settings.json 的 golden_template_dir 推导 (vehicles_dir, target)。"""
    if not settings_path.is_file():
        return None, None
    try:
        data = json.loads(settings_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return None, None
    raw = data.get("golden_template_dir")
    if not raw:
        return None, None
    tpl = Path(str(raw).replace("\\", "/"))
    if not tpl.is_absolute():
        tpl = REPO_ROOT / tpl
    if tpl.name != "_Template":
        return tpl.parent, tpl.parent / "_Template"
    return tpl.parent, tpl


def _ignore_junk(_dir: str, names: List[str]) -> List[str]:
    return [n for n in names if n.lower() in JUNK_FILES]


def _rename_asset_pair(target_dir: Path, old_stem: str, new_stem: str) -> List[Tuple[str, str]]:
    """成对重命名 .uasset / .uexp，返回实际发生的 (旧文件名, 新文件名)。"""
    renamed: List[Tuple[str, str]] = []
    for suffix in (".uasset", ".uexp"):
        src = target_dir / f"{old_stem}{suffix}"
        if not src.is_file():
            continue
        dst = target_dir / f"{new_stem}{suffix}"
        if dst.exists():
            raise FileExistsError(f"目标文件已存在: {dst.as_posix()}")
        src.rename(dst)
        renamed.append((src.name, dst.name))
    return renamed


def compute_checksum(target: Path) -> Optional[str]:
    """复用仓库算法计算目录指纹；导入失败返回 None。"""
    try:
        if str(REPO_ROOT) not in sys.path:
            sys.path.insert(0, str(REPO_ROOT))
        from carla_asset.checksum import template_checksum
        return template_checksum(target)
    except Exception:                                        # noqa: BLE001
        return None


def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="生成 CARLA 车辆黄金模板目录 _Template（复制源车型 + 按规则重命名资产）")
    parser.add_argument("--vehicles-dir",
                        help="Content/Carla/Blueprints/Vehicles 目录（缺省从 settings.json 推导）")
    parser.add_argument("--source", default="Tesla",
                        help="源车型目录名（默认 Tesla，即 vehicle.tesla.model3）")
    parser.add_argument("--target-name", default="_Template",
                        help="目标模板目录名（默认 _Template，一般不要改）")
    parser.add_argument("--settings", default=str(REPO_ROOT / "configs" / "settings.json"),
                        help="settings.json 路径（用于推导 vehicles 目录）")
    parser.add_argument("--dry-run", action="store_true", help="只打印计划，不复制不重命名")
    parser.add_argument("--force", action="store_true", help="目标目录已存在时删除后重建")
    args = parser.parse_args(argv)

    # ---- 解析目录 ---------------------------------------------------------
    if args.vehicles_dir:
        vehicles_dir = Path(str(args.vehicles_dir).replace("\\", "/"))
        target = vehicles_dir / args.target_name
    else:
        vehicles_dir, target = derive_from_settings(Path(args.settings))
        if vehicles_dir is None or target is None:
            print("错误: 未提供 --vehicles-dir，且无法从 configs/settings.json 的 "
                  "golden_template_dir 推导。", file=sys.stderr)
            print('示例: python tools/make_golden_template.py --vehicles-dir '
                  '"D:/CarlaSource/Unreal/CarlaUE4/Content/Carla/Blueprints/Vehicles" '
                  '--source Tesla', file=sys.stderr)
            return 1

    if not vehicles_dir.is_dir():
        print(f"错误: Vehicles 目录不存在: {vehicles_dir.as_posix()}", file=sys.stderr)
        return 1
    source_dir = vehicles_dir / args.source
    if not source_dir.is_dir():
        candidates = sorted(d.name for d in vehicles_dir.iterdir()
                            if d.is_dir() and not d.name.startswith("_"))
        print(f"错误: 源车型目录不存在: {source_dir.as_posix()}", file=sys.stderr)
        print("可选车型目录: " + ", ".join(candidates), file=sys.stderr)
        return 1
    if target.exists() and not args.force:
        print(f"错误: 目标目录已存在: {target.as_posix()}（确认重建请加 --force）",
              file=sys.stderr)
        return 1

    assets = sorted(p for p in source_dir.iterdir()
                    if p.is_file() and p.suffix.lower() == ".uasset")
    if not assets:
        print(f"错误: {source_dir.as_posix()} 下没有 .uasset 资产", file=sys.stderr)
        return 1

    # ---- 生成改名计划（先校验冲突，避免改到一半失败） ---------------------
    plan: List[Tuple[Path, Optional[str], Optional[str]]] = []
    used: dict = {}
    errors: List[str] = []
    for ua in assets:
        category, new_stem = classify(ua.stem)
        if new_stem is None:
            plan.append((ua, None, None))
            continue
        if new_stem in used:
            errors.append(f"命名冲突: {ua.stem} 与 {used[new_stem]} 都映射到 {new_stem}")
            continue
        used[new_stem] = ua.stem
        plan.append((ua, category, new_stem))
    if errors:
        for e in errors:
            print("错误: " + e, file=sys.stderr)
        return 1

    print(f"[源目录] {source_dir.as_posix()}")
    print(f"[目标  ] {target.as_posix()}")
    print(f"[计划  ] 复制 {len(assets)} 个资产并重命名：")
    for ua, category, new_stem in plan:
        if new_stem:
            print(f"  {ua.name:<40} -> {new_stem}.uasset  [{category}]")
        else:
            print(f"  {ua.name:<40}    保持原名（未匹配模板命名规则）")
    if not any(cat == "vehicle_bp" for _, cat, _ in plan):
        print("警告: 未发现 BP_ 开头的主车辆蓝图，请确认 --source 目录是否正确。")

    if args.dry_run:
        print("[dry-run] 未做任何文件改动。")
        return 0

    # ---- 复制 + 重命名 ------------------------------------------------------
    try:
        if target.exists():
            shutil.rmtree(target)
        shutil.copytree(source_dir, target, ignore=_ignore_junk)
        renamed_log: List[Tuple[str, str]] = []
        for ua, _category, new_stem in plan:
            if new_stem:
                renamed_log.extend(_rename_asset_pair(target, ua.stem, new_stem))
    except OSError as e:
        print(f"错误: 文件操作失败: {e}", file=sys.stderr)
        return 2

    print("\n[完成] 改名结果：")
    if renamed_log:
        for old_name, new_name in renamed_log:
            print(f"  {old_name} -> {new_name}")
    else:
        print("  （无改名）")

    checksum = compute_checksum(target)
    print("\n[指纹]")
    if checksum:
        print(f"  golden_template_checksum = {checksum}")
        print("  请将该值写入每个车辆 Manifest（manifests/vehicles/*.json）的 "
              "golden_template_checksum 字段。")
    else:
        print("  未能导入 carla_asset.checksum 计算指纹，请在仓库根手动执行：")
        print(f'  python -c "from carla_asset.checksum import template_checksum; '
              f'print(template_checksum(r\'{target.as_posix()}\'))"')

    print("\n[下一步]")
    print("  1. 用 UE 编辑器打开 CARLA 工程，确认 _Template 内蓝图可编译、引用正确后保存；")
    print("  2. 将上面的指纹写入全部车辆 Manifest；")
    print("  3. 运行 carla-asset build-vehicle --manifest <manifest> --dry-run 验证指纹一致。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
