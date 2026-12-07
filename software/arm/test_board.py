"""Run the three prepared applications and capture their UART benchmark results."""

import argparse
import csv
import os
from pathlib import Path
import re
import select
import subprocess
import termios
import tempfile
import time


REPO = Path(__file__).resolve().parents[2]
RESULTS = REPO / "experiments/board_validation"


def run(variant, serial_port, container, xsct, work):
    output = work / variant
    output.mkdir()
    capture = output / "uart.txt"
    launch = output / "board_launch.txt"
    fd = os.open(serial_port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    previous = termios.tcgetattr(fd)
    settings = termios.tcgetattr(fd)
    settings[0] = settings[1] = settings[3] = 0
    settings[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
    settings[4] = settings[5] = termios.B115200
    settings[6][termios.VMIN] = settings[6][termios.VTIME] = 0
    termios.tcsetattr(fd, termios.TCSANOW, settings)
    termios.tcflush(fd, termios.TCIFLUSH)
    command = ["podman", "exec", "--workdir", "/tmp", container, xsct,
               str(REPO / "software/arm/run_board.tcl"), variant]
    received = bytearray()
    process = None
    try:
        with launch.open("wb") as log:
            process = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT)
            deadline = time.monotonic() + 180
            stopped_at = None
            while time.monotonic() < deadline:
                readable, _, _ = select.select([fd], [], [], 0.2)
                if readable:
                    chunk = os.read(fd, 65536)
                    received.extend(chunk)
                    capture.write_bytes(received)
                    print(chunk.decode("utf-8", errors="replace"), end="", flush=True)
                if process.poll() is not None:
                    if stopped_at is None:
                        stopped_at = time.monotonic()
                    if time.monotonic() - stopped_at >= 1:
                        break
            if process.poll() is None:
                process.terminate()
                process.wait(timeout=10)
                raise TimeoutError(f"{variant}: debug session timed out")
    finally:
        termios.tcsetattr(fd, termios.TCSANOW, previous)
        os.close(fd)
        capture.write_bytes(received)
    if process.returncode != 0:
        raise RuntimeError(f"{variant}: debugger failed; inspect {launch}")
    text = received.decode("utf-8", errors="replace")
    parse_capture(variant, text)
    return text


def parse_capture(variant, text):
    marker = f"MLP {variant} base=0x40000000"
    if marker not in text or "PASS: 64/64 labels in warmup and all measured batches" not in text or "FAIL:" in text:
        raise ValueError(f"{variant}: missing PASS or unexpected UART output")
    rows = []
    fields = ["variant", "test", "iterations", "batch_samples", "timer_hz", "total_ticks",
              "min_ticks", "max_ticks", "mean_ns"]
    for line in text.splitlines():
        if line.startswith(variant + ","):
            values = next(csv.reader([line]))
            row = dict(zip(fields, values, strict=True))
            for key in fields[2:]:
                row[key] = int(row[key])
            if row["iterations"] != 1000 or row["batch_samples"] != 64 or row["total_ticks"] <= 0:
                raise ValueError(f"{variant}: invalid benchmark counts or stopped timer")
            row["mean_seconds"] = row["total_ticks"] / (row["timer_hz"] * row["iterations"])
            row["samples_per_second"] = 64 / row["mean_seconds"]
            rows.append(row)
    if {r["test"] for r in rows} != {"run_ps_observed", "batch_input_to_output"} or len(rows) != 2:
        raise ValueError(f"{variant}: incomplete timing output")
    return rows


def render_report(captures):
    lines = ["# ARM C benchmark performance", "",
             "Arty Z7-20; Cortex-A9 650 MHz; PL 100 MHz; global timer 325 MHz; Vitis 2022.1 ARM GCC 11.2.0 with `-O2`. All variants share the same C source, BSP, AXI-Lite register map and dataset.", "",
             "## Measurement method", "",
             "Weights are loaded once. Five warmup batches precede 1000 individually timed RUN batches and 1000 individually timed input-to-output batches. Every batch contains the same supplied 64 samples; all labels are checked after every batch.", "",
             "RUN includes command submission, completion polling and status read with weights/input already committed. Input-to-output timing also includes writing 448 input bytes, LOAD_INPUT and reading 64 output labels. Label checks and UART printing are outside both timed regions. Weight setup, JTAG download and PC-to-board transfer are excluded.", "",
             "Means use `total_ticks / (timer_hz * iterations)`, rather than the integer-rounded `mean_ns` field. Timer ticks are not PL clock cycles.", "",
             "## Results", "", "All captured batches passed the 64-label check.", "",
             "| Version | Test | Mean (us) | Min (us) | Max (us) | Throughput (Msamples/s) |",
             "|---|---|---:|---:|---:|---:|"]
    stats = {}
    for variant in ["P0", "P1A", "P2A"]:
        if variant in captures:
            stats[variant] = {r["test"]: r for r in parse_capture(variant, captures[variant])}
            for row in stats[variant].values():
                label = "RUN" if row["test"] == "run_ps_observed" else "Input to output"
                lines.append(f"| {variant} | {label} | {row['mean_seconds']*1e6:.3f} | {row['min_ticks']/row['timer_hz']*1e6:.3f} | {row['max_ticks']/row['timer_hz']*1e6:.3f} | {row['samples_per_second']/1e6:.3f} |")
    if "P0" in stats and "P2A" in stats:
        speedup = stats["P0"]["run_ps_observed"]["mean_seconds"] / stats["P2A"]["run_ps_observed"]["mean_seconds"]
        reduction = 100 * (1 - stats["P2A"]["batch_input_to_output"]["mean_seconds"] / stats["P0"]["batch_input_to_output"]["mean_seconds"])
        lines += ["", "## Analysis", "", f"P2A achieves a {speedup:.3f}x PS-observed RUN speedup over P0. Complete batch latency decreases by {reduction:.2f}%. Transfer and input-commit overhead dominate the complete AXI-Lite transaction."]
    lines += ["", "## Captured UART output"]
    for variant in ["P0", "P1A", "P2A"]:
        if variant in captures:
            text = "\n".join(line for line in captures[variant].splitlines() if line.strip())
            lines += ["", f"### {variant}", "", "```text", text, "```"]
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--serial", required=True)
    parser.add_argument("--container", default="vivado-2022.1")
    parser.add_argument("--xsct", required=True, help="XSCT path inside the container")
    parser.add_argument("--variants", nargs="+", choices=["P0", "P1A", "P2A"], default=["P0", "P1A", "P2A"])
    parser.add_argument("--replace", action="store_true", help="Replace selected measurements in the existing ARM report")
    args = parser.parse_args()
    report = RESULTS / "arm_performance.md"
    if report.exists() and not args.replace:
        raise ValueError("ARM report already exists; use --replace for a deliberate rerun")
    captures = dict(re.findall(r"### (P0|P1A|P2A)\n\n```text\n(.*?)\n```", report.read_text(), re.S)) if report.exists() else {}
    work = Path(tempfile.mkdtemp(prefix="mlp-board-"))
    print(f"Temporary UART/debug logs: {work}", flush=True)
    for variant in args.variants:
        print(f"Running {variant}", flush=True)
        captures[variant] = run(variant, args.serial, args.container, args.xsct, work)
        report.write_text(render_report(captures))
        print(f"{variant}: labels and timing PASS", flush=True)


if __name__ == "__main__":
    main()
