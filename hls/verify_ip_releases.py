"""Verify packaged IP variants against the pre-package synthesized RTL."""

import hashlib
import json
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
import zipfile


REPO = Path(__file__).resolve().parents[1]
BUILD = REPO.parent / "MLP_HLS_BUILD"
BASELINE = BUILD / "ip_release_logs" / "prepackage_hdl_sha256.json"
VARIANTS = {
    "P0_baseline": "mlp_wrapper_p0",
    "P1A_hidden_parallel": "mlp_wrapper_p1a",
    "P2A_hidden_output_dataflow": "mlp_wrapper_p2a",
}
SPIRIT = "{http://www.spiritconsortium.org/XMLSchema/SPIRIT/1685-2009}"
XILINX = "{http://www.xilinx.com}"


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def inspect(variant, ip_name, baseline):
    path = REPO / "releases" / "ip" / variant / f"{ip_name}.zip"
    if not path.is_file():
        raise ValueError(f"Missing release ZIP: {path}")
    with zipfile.ZipFile(path) as archive:
        bad = archive.testzip()
        if bad:
            raise ValueError(f"Corrupt ZIP member in {path}: {bad}")
        names = archive.namelist()
        if any(n.startswith("/") or ".." in Path(n).parts for n in names):
            raise ValueError(f"Unsafe ZIP member in {path}")
        root = ET.fromstring(archive.read("component.xml"))
        vendor = root.findtext(f"{SPIRIT}vendor")
        library = root.findtext(f"{SPIRIT}library")
        name = root.findtext(f"{SPIRIT}name")
        version = root.findtext(f"{SPIRIT}version")
        xilinx_version = root.findtext(f".//{XILINX}xilinxVersion")
        expected = ("xilinx.com", "hls", ip_name, "1.0", "2024.2")
        actual = (vendor, library, name, version, xilinx_version)
        if actual != expected:
            raise ValueError(f"Unexpected IP metadata in {path}: {actual}; expected {expected}")
        hdl = {
            n: sha256(archive.read(n))
            for n in names
            if n.startswith("hdl/") and n.endswith((".v", ".vhd"))
        }
        if hdl != baseline[variant]["hdl_sha256"]:
            raise ValueError(f"HDL differs from the pre-package synthesized {variant} RTL: {path}")
    return path, {
        "variant": variant,
        "file": path.name,
        "sha256": sha256(path.read_bytes()),
        "ip_vlnv": ":".join(actual[:4]),
        "vitis_hls_version": xilinx_version,
        "part": "xc7z020-clg400-1",
        "target_clock_ns": 10,
        "top": "mlp_wrapper",
        "hdl_files": len(hdl),
        "hdl_matches_prepackage_synthesis": True,
        "synthesis_and_cosimulation": "PASS in corresponding experiments directory",
        "source_note": (
            "P0/P1A source states are historical uncommitted experiment states; "
            "this package reuses their existing synthesized RTL."
            if variant != "P2A_hidden_output_dataflow"
            else "P2A source is compute/mlp.cpp in the current Git working tree."
        ),
    }


def main():
    baseline = json.loads(BASELINE.read_text())
    results = [inspect(v, n, baseline) for v, n in VARIANTS.items()]
    for path, manifest in results:
        directory = path.parent
        (directory / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
        (directory / "SHA256SUMS").write_text(f"{manifest['sha256']}  {path.name}\n")
        readme = directory / "README.md"
        text = readme.read_text()
        text = text.replace(
            "Status: package command pending; do not distribute this directory until `manifest.json` and the ZIP are present and verified.",
            "Status: packaged and verified against the existing synthesized RTL; see `manifest.json` and `SHA256SUMS`.",
        )
        readme.write_text(text)
        print(f"PASS {manifest['variant']}: {path} ({manifest['sha256']})")


if __name__ == "__main__":
    try:
        main()
    except (OSError, KeyError, ValueError, zipfile.BadZipFile, ET.ParseError) as error:
        print(f"Release verification failed: {error}", file=sys.stderr)
        sys.exit(1)
