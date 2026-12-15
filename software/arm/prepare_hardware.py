"""Extract the bitstream and PS initialization required by run_board.tcl."""

import argparse
from pathlib import Path
import shutil
import zipfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("variant", choices=["P0", "P1A", "P2A"])
    parser.add_argument("--xsa", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[3]
    directory = args.output or root / "hardware" / args.variant
    name = "mlp_" + args.variant.lower()
    xsa = (args.xsa or directory / f"{name}.xsa").resolve()
    with zipfile.ZipFile(xsa) as archive:
        initializers = [n for n in archive.namelist() if Path(n).name == "ps7_init.tcl"]
        bitstreams = [n for n in archive.namelist() if n.endswith(".bit")]
        if len(initializers) != 1 or len(bitstreams) != 1:
            raise ValueError("Expected one ps7_init.tcl and one included bitstream in the XSA")
        init = archive.read(initializers[0])
        bit = archive.read(bitstreams[0])
    directory.mkdir(parents=True, exist_ok=True)
    destination = directory / f"{name}.xsa"
    if destination.resolve() != xsa:
        shutil.copyfile(xsa, destination)
    (directory / "ps7_init.tcl").write_bytes(init)
    (directory / "design_1_wrapper.bit").write_bytes(bit)
    print(f"Prepared {args.variant} hardware in {directory}")


if __name__ == "__main__":
    main()
