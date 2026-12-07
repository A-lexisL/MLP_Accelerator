"""Send encoded MLP inputs over UART, validate results and save CSV output."""

import argparse
import csv
import json
from pathlib import Path
import sys
import time

from mlp_inference import infer, read_matrix, write_column


class ProtocolError(RuntimeError):
    pass


class Link:
    def __init__(self, serial_port, transcript):
        self.port = serial_port
        self.transcript = transcript

    def send(self, text):
        payload = (text + "\n").encode("ascii")
        self.transcript.write("TX " + text + "\n")
        if self.port.write(payload) != len(payload):
            raise ProtocolError("Incomplete UART write")
        self.port.flush()

    def receive(self):
        payload = self.port.readline(512)
        if not payload.endswith(b"\n"):
            raise ProtocolError(f"UART timeout or incomplete line: {payload!r}")
        try:
            text = payload.decode("ascii").strip()
        except UnicodeDecodeError as error:
            raise ProtocolError("Non-ASCII UART response; check baud rate") from error
        self.transcript.write("RX " + text + "\n")
        return text

    def expect(self, expected):
        actual = self.receive()
        if actual != expected:
            raise ProtocolError(f"Expected {expected!r}, received {actual!r}")

    def synchronize(self):
        self.port.reset_input_buffer()
        # Terminate a partially sent row, then restart any incomplete batch.
        self.send("\nPING")
        for _ in range(8):
            message = self.receive()
            if message == "READY,MLP1,64":
                return
            if not message.startswith("ERR,"):
                raise ProtocolError(f"Unexpected handshake: {message!r}")
        raise ProtocolError("Could not synchronize with MLP1 firmware")


def run_batch(link, samples):
    count = len(samples)
    started = time.perf_counter()
    link.send(f"RUN,{count}")
    link.expect(f"BEGIN,{count}")
    for index, sample in enumerate(samples, 1):
        link.send(",".join(str(value) for value in sample))
        link.expect(f"ACK,{index}")

    outputs, labels = [], []
    for index in range(1, count + 1):
        fields = link.receive().split(",")
        if len(fields) != 4 or fields[:2] != ["RESULT", str(index)]:
            raise ProtocolError(f"Invalid or out-of-order result: {fields!r}")
        try:
            output, label = int(fields[2]), int(fields[3])
        except ValueError as error:
            raise ProtocolError("Result contains a non-integer") from error
        if not 0 <= output <= 0xFFFFFFFF or label != int(output >= 128):
            raise ProtocolError(f"Invalid output or label: {fields!r}")
        outputs.append(output)
        labels.append(label)

    fields = link.receive().split(",")
    if len(fields) != 3 or fields[0] != "TIME":
        raise ProtocolError(f"Missing timing record: {fields!r}")
    try:
        ticks, frequency = int(fields[1]), int(fields[2])
    except ValueError as error:
        raise ProtocolError("Invalid timing record") from error
    if ticks < 0 or frequency <= 0:
        raise ProtocolError("Invalid timer ticks or frequency")
    link.expect(f"DONE,{count}")
    wall_ms = (time.perf_counter() - started) * 1000
    return outputs, labels, {
        "samples": count, "ticks": ticks, "timer_hz": frequency,
        "compute_us": ticks * 1_000_000 / frequency,
        "end_to_end_ms": wall_ms,
    }


def positive_int(text):
    value = int(text)
    if value < 1:
        raise argparse.ArgumentTypeError("must be positive")
    return value


def main():
    script = Path(__file__).resolve()
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="for example COM4")
    parser.add_argument("--baud", type=positive_int, default=115200)
    parser.add_argument("--input-dir", type=Path, default=script.parent / "data")
    parser.add_argument("--x", type=Path, help="override input X.csv")
    parser.add_argument("--skip-labels", action="store_true",
                        help="for custom inputs without matching ground truth")
    parser.add_argument("--batch-size", type=positive_int, default=64)
    parser.add_argument("--timeout", type=positive_int, default=10,
                        help="seconds allowed per response line")
    parser.add_argument("--output-dir", type=Path,
                        default=script.parents[1] / "outputs" / "uart")
    args = parser.parse_args()
    if args.batch_size > 64:
        parser.error("--batch-size must be in 1..64")

    try:
        import serial
    except ImportError:
        parser.exit(2, "Install the serial library: python -m pip install pyserial\n")

    samples = read_matrix(args.x or args.input_dir / "X.csv", 7)
    hidden = read_matrix(args.input_dir / "w_hid.csv", 2, 8)
    output_weights = [row[0] for row in read_matrix(args.input_dir / "w_out.csv", 1, 3)]
    sigmoid = read_matrix(args.input_dir / "sigmoid.csv", 256, 1)[0]
    expected_outputs, expected_labels = infer(samples, hidden, output_weights, sigmoid)
    ground_truth = None
    if not args.skip_labels:
        ground_truth = [row[0] for row in read_matrix(
            args.input_dir / "labels.csv", 1, len(samples))]
        if any(label not in (0, 1) for label in ground_truth):
            raise ValueError("labels.csv must contain only 0 or 1")

    args.output_dir.mkdir(parents=True, exist_ok=True)
    outputs, labels, timings = [], [], []
    with (args.output_dir / "transcript.txt").open("w", encoding="utf-8", buffering=1) as log:
        # Windows allows one process to own COM4: disconnect Vitis Serial Monitor.
        with serial.Serial(args.port, args.baud, timeout=args.timeout,
                           write_timeout=args.timeout, xonxoff=False,
                           rtscts=False, dsrdtr=False) as port:
            link = Link(port, log)
            link.synchronize()
            print(f"Connected: {args.port}, {args.baud} baud, MLP1 firmware")
            for offset in range(0, len(samples), args.batch_size):
                batch = samples[offset:offset + args.batch_size]
                batch_outputs, batch_labels, timing = run_batch(link, batch)
                outputs.extend(batch_outputs)
                labels.extend(batch_labels)
                timing["batch"] = len(timings) + 1
                timings.append(timing)
                print(f"Batch {timing['batch']}: {len(batch)} samples, "
                      f"compute {timing['compute_us']:.3f} us, "
                      f"end to end {timing['end_to_end_ms']:.3f} ms")

    write_column(args.output_dir / "result_fromUART.csv", outputs)
    write_column(args.output_dir / "labels_fromUART.csv", labels)
    with (args.output_dir / "timings.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=[
            "batch", "samples", "ticks", "timer_hz", "compute_us", "end_to_end_ms"])
        writer.writeheader()
        writer.writerows(timings)

    numeric_matches = sum(a == b for a, b in zip(outputs, expected_outputs))
    label_matches = sum(a == b for a, b in zip(labels, expected_labels))
    summary = {
        "samples": len(samples), "port": args.port, "baud": args.baud,
        "batch_size": args.batch_size, "outputs_match_python": numeric_matches,
        "labels_match_python": label_matches, "batches": timings,
    }
    print(f"Encoded outputs matched Python: {numeric_matches}/{len(samples)}")
    print(f"Predicted labels matched Python: {label_matches}/{len(samples)}")
    if ground_truth is not None:
        accuracy = sum(a == b for a, b in zip(labels, ground_truth))
        summary["labels_match_ground_truth"] = accuracy
        print(f"Labels matched labels.csv: {accuracy}/{len(samples)}")
    (args.output_dir / "summary.json").write_text(
        json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(f"Saved results: {args.output_dir.resolve()}")
    if numeric_matches != len(samples) or label_matches != len(samples):
        return 1
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, ProtocolError) as error:
        print(f"Error: {error}", file=sys.stderr)
        raise SystemExit(2)
