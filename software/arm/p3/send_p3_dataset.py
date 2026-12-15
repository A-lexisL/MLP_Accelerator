#!/usr/bin/env python3
"""
Send X_serial.txt to the Arty Z7 P3 application over one UART/COM port.

Usage:
    python send_p3_dataset.py --port COM6
    python send_p3_dataset.py --port COM6 --file X_serial.txt

Requires:
    pip install pyserial
"""

import argparse
import pathlib
import sys
import threading
import time

import serial


def load_rows(path: pathlib.Path):
    rows = []
    for line_no, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = [p.strip() for p in line.replace(" ", ",").split(",") if p.strip()]
        try:
            vals = [int(p) for p in parts]
        except ValueError as exc:
            raise SystemExit(f"{path}:{line_no}: non-integer value") from exc
        if len(vals) != 7:
            raise SystemExit(f"{path}:{line_no}: expected 7 values, got {len(vals)}")
        if any(v < 0 or v > 255 for v in vals):
            raise SystemExit(f"{path}:{line_no}: all values must be 0..255")
        rows.append(vals)

    if len(rows) != 64:
        raise SystemExit(f"{path}: expected 64 rows, got {len(rows)}")
    return rows


def read_until_prompt(ser):
    """Mirror board output until the load-confirmation prompt appears."""
    target = b"Load serial dataset now? [y/N]:"
    buf = bytearray()

    while target not in buf:
        chunk = ser.read(1)
        if not chunk:
            continue
        sys.stdout.buffer.write(chunk)
        sys.stdout.buffer.flush()
        buf.extend(chunk)
        if len(buf) > 4096:
            del buf[:-2048]


def mirror_forever(ser, stop_event):
    while not stop_event.is_set():
        try:
            chunk = ser.read(256)
        except serial.SerialException:
            break
        if chunk:
            sys.stdout.buffer.write(chunk)
            sys.stdout.buffer.flush()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", required=True, help="Windows COM port, e.g. COM6")
    parser.add_argument("--file", default="X_serial.txt")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--row-delay", type=float, default=0.03,
                        help="seconds between rows; default 0.03")
    args = parser.parse_args()

    path = pathlib.Path(args.file)
    rows = load_rows(path)

    print(f"[PC] Dataset OK: {len(rows)} samples x 7 features = 448 values")
    print(f"[PC] Opening {args.port} at {args.baud} baud...")
    print("[PC] IMPORTANT: Vitis Serial Monitor/PuTTY must not have this COM port open.")

    with serial.Serial(args.port, args.baud, timeout=0.1) as ser:
        time.sleep(0.2)
        ser.reset_input_buffer()

        print("[PC] Waiting for ARM load prompt...")
        read_until_prompt(ser)

        answer = input("\n[PC] Load serial dataset now? [y/N]: ").strip().lower()
        if answer != "y":
            ser.write(b"n\n")
            ser.flush()
            print("[PC] Cancelled.")
            return

        # Board-side uart_confirm_load() expects y followed by EOL.
        ser.write(b"y\n")
        ser.flush()
        time.sleep(0.05)

        # Mirror board messages while sending.
        stop_event = threading.Event()
        reader = threading.Thread(target=mirror_forever,
                                  args=(ser, stop_event),
                                  daemon=True)
        reader.start()

        print("[PC] Sending dataset...")
        for idx, row in enumerate(rows, 1):
            payload = ",".join(str(v) for v in row) + "\n"
            ser.write(payload.encode("ascii"))
            ser.flush()

            # PC-side visible progress.
            print(f"[PC] TX row {idx:02d}/64: {payload.strip()}")
            time.sleep(args.row_delay)

        print("[PC] All 448 values sent.")
        print("[PC] Waiting for predictions and benchmark output. Press Ctrl+C when finished.")

        try:
            while True:
                time.sleep(0.2)
        except KeyboardInterrupt:
            print("\n[PC] Closing serial connection.")
        finally:
            stop_event.set()
            reader.join(timeout=0.5)


if __name__ == "__main__":
    main()
