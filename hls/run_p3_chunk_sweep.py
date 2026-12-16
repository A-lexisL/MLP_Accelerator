"""Run the P3 HLS sweep in a separate build directory (Vitis 2024.2)."""
import argparse
from pathlib import Path
import re
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SIZES = (4, 8, 16, 32, 64)


def run_case(base, size, package, config_only):
    work = base / f"chunk_{size}"
    work.mkdir(parents=True, exist_ok=False)
    cfg = work / "hls_config.cfg"
    lines = ["part=xc7z020-clg400-1", "", "[hls]", "clock=10ns", "clock_uncertainty=27%", "flow_target=vivado",
             f"syn.cflags=-DMLP_CHUNK_SIZE={size}", f"tb.cflags=-DMLP_CHUNK_SIZE={size}",
             "syn.top=mlp_maxi_wrapper"]
    for kind, files in [
        ("syn", ["compute/mlp.cpp", "compute/mlp.h", "wrapper/mlp_maxi_wrapper.cpp",
                 "wrapper/mlp_maxi_wrapper.h"]),
        ("tb", ["tests/" + name for name in ("test_mlp_maxi_wrapper.cpp", "X.inc",
                                             "w_hid.inc", "w_out.inc", "labels.inc", "sigmoid.csv")])
    ]:
        for name in files:
            path = (ROOT / name).resolve(strict=True)
            lines.append(f"{kind}.file={path.as_posix()}")
    cfg.write_text("\n".join(lines) + "\n", encoding="utf-8")
    if config_only:
        return
    stages = [("csim", "vitis-run", "--csim"), ("synth", "v++", "-c"),
              ("cosim", "vitis-run", "--cosim")]
    if package:
        stages.append(("package", "vitis-run", "--package"))
    for stage, tool, flag in stages:
        log = work / (stage + ".log")
        print(work.name, stage, log, flush=True)
        with log.open("wb") as out:
            subprocess.run([shutil.which(tool) or tool, flag, "--mode", "hls",
                            "--config", str(cfg), "--work_dir", str(work)],
                           cwd=work, stdout=out, stderr=subprocess.STDOUT, check=True)
        if stage == "csim" and b"PASS: m_axi ping-pong" not in log.read_bytes():
            raise RuntimeError(f"Missing CSim PASS in {log}")
        if stage == "synth" and not (work / "hls/syn/report/mlp_maxi_wrapper_csynth.rpt").is_file():
            raise RuntimeError(f"Missing synthesis report, see {log}")
        if stage == "cosim":
            report = work / "hls/sim/report/mlp_maxi_wrapper_cosim.rpt"
            if not re.search(rb"\|\s*Verilog\s*\|\s*Pass\s*\|", report.read_bytes()):
                raise RuntimeError(f"Verilog CoSim failed, see {log}")
        if stage == "package" and not list(work.rglob("*mlp_maxi_wrapper*.zip")):
            raise RuntimeError(f"Missing IP ZIP, see {log}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--sizes", nargs="+", type=int, choices=SIZES, default=SIZES)
    parser.add_argument("--package", action="store_true")
    parser.add_argument("--config-only", action="store_true")
    args = parser.parse_args()
    base = args.out.resolve()
    if ROOT == base or ROOT in base.parents:
        parser.error("Choose a build directory outside the repository")
    if not args.config_only and any(not shutil.which(t) for t in ("vitis-run", "v++")):
        parser.error("Initialize Vitis 2024.2 or use --config-only")
    for size in args.sizes:
        run_case(base, size, args.package, args.config_only)


if __name__ == "__main__":
    main()
