"""Prepare and run the retained P0/P1A/P2A sources with Vitis HLS 2024.2."""

import argparse
from pathlib import Path
import shlex
import subprocess


def prepare(variant, build_root):
    """Write a configuration for the selected source tree and build directory."""
    snapshots = Path(__file__).resolve().parent / "snapshots"
    source = snapshots / variant

    work = build_root.resolve() / variant
    work.mkdir(parents=True, exist_ok=True)
    lines = ["part=xc7z020-clg400-1", "", "[hls]", "clock=10ns",
             "clock_uncertainty=27%", "flow_target=vivado", "syn.top=mlp_wrapper"]
    for name in ["compute/mlp.cpp", "compute/mlp.h",
                 "wrapper/mlp_wrapper.cpp", "wrapper/mlp_wrapper.h"]:
        lines.append(f"syn.file={(source / name).as_posix()}")
    for name in ["test_mlp_wrapper.cpp", "X.inc", "w_hid.inc", "w_out.inc",
                 "labels.inc", "sigmoid.csv"]:
        lines.append(f"tb.file={(source / 'tests' / name).as_posix()}")
    config = work / "hls_config.cfg"
    config.write_text("\n".join(lines) + "\n")
    return work, config


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("variant", choices=["P0", "P1A", "P2A"])
    parser.add_argument("--stage", choices=["csim", "synth", "cosim", "package"],
                        default="package", help="Run through this stage")
    parser.add_argument("--prepare-only", action="store_true",
                        help="Write the configuration and print commands without running HLS")
    parser.add_argument("--build-root", type=Path,
                        default=Path(__file__).resolve().parents[2] / "MLP_HLS_BUILD" / "reproduce")
    parser.add_argument("--vpp", default="v++")
    parser.add_argument("--vitis-run", default="vitis-run")
    args = parser.parse_args()
    work, config = prepare(args.variant, args.build_root)
    common = ["--mode", "hls", "--config", str(config), "--work_dir", str(work)]
    stages = [
        ("csim", [args.vitis_run, "--csim", *common]),
        ("synth", [args.vpp, "-c", *common]),
        ("cosim", [args.vitis_run, "--cosim", *common]),
        ("package", [args.vitis_run, "--package", *common]),
    ]
    for stage, command in stages:
        print(shlex.join(command), flush=True)
        if not args.prepare_only:
            subprocess.run(command, check=True, cwd=work)
        if stage == args.stage:
            break


if __name__ == "__main__":
    main()
