"""Stage the P3 sources into a fresh Vitis 2024.2 Empty Application, then build in the IDE."""
from pathlib import Path
import argparse
import shutil

src = Path(__file__).resolve().parent
root = src.parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("application", type=Path)
args = parser.parse_args()
dest = args.application.resolve() / "src"
if root in dest.parents or not (dest / "CMakeLists.txt").is_file():
    parser.error("Expected a Vitis Empty Application outside the checkout")
if any((dest / name).exists() for name in ("main.c", "ip", "data", "UserConfig.cmake.orig", "lscript.ld.orig")):
    parser.error("Use a fresh application to avoid overwriting existing work")
for name in ("UserConfig.cmake", "lscript.ld"):
    if (dest / name).exists():
        shutil.copy2(dest / name, dest / (name + ".orig"))
    shutil.copy2(src / name, dest)
(dest / "data").mkdir()
(dest / "ip").mkdir()
for name in ("labels.inc", "w_hid.inc", "w_out.inc"):
    shutil.copy2(root / "tests" / name, dest / "data")
for name in ("xmlp_maxi_wrapper.c", "xmlp_maxi_wrapper.h", "xmlp_maxi_wrapper_hw.h"):
    shutil.copy2(src / "ip" / name, dest / "ip")
(dest / "main.c").write_text((src / "main.c").read_text().replace("../../../tests/", "data/"))
print("Sources ready. Select Build in the Vitis Application flow.")
