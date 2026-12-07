"""Optional connected-board check for UART rejection and resynchronization."""

import argparse
import io
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from serial_client import Link, run_batch


def check(port_name):
    import serial

    log = io.StringIO()
    with serial.Serial(port_name, 115200, timeout=3, write_timeout=3) as port:
        link = Link(port, log)
        link.synchronize()
        for command in ("RUN,0", "RUN,65", "RUN,-1"):
            link.send(command)
            link.expect("ERR,COMMAND")
        link.send("x" * 120)
        link.expect("ERR,LINE")
        link.send("RUN,2")
        link.expect("BEGIN,2")
        for row in ("256,1,2,3,4,5,6", "1,2,3,4,5,6",
                    "1,2,3,4,5,6,7,8", "1,2,3,4,5,6,-1",
                    "1,2,3,4,5,6,\x00"):
            link.send(row)
            link.expect("ERR,ROW,1")
        link.send("63,54,73,87,87,63,77\r")
        link.expect("ACK,1")
        link.send("PING")
        link.expect("READY,MLP1,64")
        outputs, labels, timing = run_batch(link, [[63, 54, 73, 87, 87, 63, 77]])
        assert outputs == [61] and labels == [0], (outputs, labels)
        assert timing["timer_hz"] > 0
        link.send("PING")
        link.expect("READY,MLP1,64")
    return log.getvalue()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True)
    parser.add_argument("--log", type=Path)
    args = parser.parse_args()
    transcript = check(args.port)
    if args.log:
        args.log.parent.mkdir(parents=True, exist_ok=True)
        args.log.write_text(transcript, encoding="utf-8")
    print("PASS: invalid counts/rows, long lines, CRLF, interrupted batch, PING recovery and next inference")
