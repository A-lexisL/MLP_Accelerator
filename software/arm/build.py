"""Build the Cortex-A9 benchmark using an exported Vitis 2022 standalone BSP."""

import argparse
import hashlib
import json
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--variant", choices=["P0", "P1A", "P2A"], required=True)
    parser.add_argument("--bsp", type=Path, required=True,
                        help="Exported standalone domain containing bspinclude and bsplib")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--compiler", default="arm-none-eabi-gcc")
    args = parser.parse_args()
    source = Path(__file__).resolve().parent
    repo = source.parents[1]
    bsp = args.bsp.resolve()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    stem = "mlp_" + args.variant.lower() + "_benchmark"
    elf = output / (stem + ".elf")
    command = [
        args.compiler, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2", "-g",
        "-mcpu=cortex-a9", "-mfpu=vfpv3", "-mfloat-abi=hard",
        f'-DMLP_VARIANT="{args.variant}"',
        f"-I{bsp / 'bspinclude/include'}", f"-I{repo / 'tests'}",
        str(source / "main.c"), str(source / "mlp_device.c"),
        f"-L{bsp / 'bsplib/lib'}", f"-specs={source / 'standalone.spec'}",
        f"-Wl,-T,{source / 'lscript.ld'}", "-Wl,--build-id=none",
        f"-Wl,-Map,{output / (stem + '.map')}", "-o", str(elf),
        "-Wl,--start-group", "-lxil", "-lgcc", "-lc", "-Wl,--end-group",
    ]
    subprocess.run(command, check=True)
    compiler_version = subprocess.check_output([args.compiler, "--version"], text=True).splitlines()[0]
    inputs = [source / n for n in ["main.c", "mlp_device.c", "mlp_device.h",
                                    "lscript.ld", "standalone.spec", "ip/xmlp_wrapper_hw.h"]]
    inputs += [repo / "tests" / n for n in ["X.inc", "w_hid.inc", "w_out.inc", "labels.inc"]]
    inputs += [bsp / "bspinclude/include/xparameters.h", bsp / "bsplib/lib/libxil.a"]
    manifest = {
        "variant": args.variant,
        "compiler": compiler_version,
        "command": command,
        "elf_sha256": hashlib.sha256(elf.read_bytes()).hexdigest(),
        "inputs_sha256": {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in inputs},
    }
    (output / "build_manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"Built {elf}")


if __name__ == "__main__":
    main()
