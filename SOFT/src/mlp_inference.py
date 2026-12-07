import argparse
import csv
from pathlib import Path


SCALE = 256
THRESHOLD = 128
FEATURES = 7
HIDDEN_NEURONS = 2


def read_matrix(path, columns, expected_rows=None):
    """Read a headerless matrix of decimal integers in the range 0..255."""
    with path.open("r", encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.reader(stream))
    if not rows:
        raise ValueError(f"{path}: empty input")
    if expected_rows is not None and len(rows) != expected_rows:
        raise ValueError(f"{path}: expected {expected_rows} rows, got {len(rows)}")

    matrix = []
    for row_number, row in enumerate(rows, start=1):
        if len(row) != columns:
            raise ValueError(
                f"{path}, row {row_number}: expected {columns} columns, got {len(row)}"
            )
        try:
            values = [int(cell.strip()) for cell in row]
        except ValueError as error:
            raise ValueError(
                f"{path}, row {row_number}: expected integers without a header"
            ) from error
        if any(value < 0 or value >= SCALE for value in values):
            raise ValueError(f"{path}, row {row_number}: values must be in 0..255")
        matrix.append(values)
    return matrix


def infer(samples, hidden_weights, output_weights, sigmoid):
    results = []
    labels = []
    for sample_number, sample in enumerate(samples, start=1):
        hidden = []
        for neuron in range(HIDDEN_NEURONS):
            # Bias and products must share the /65536 scale before addition.
            accumulator = hidden_weights[0][neuron] * SCALE
            for feature in range(FEATURES):
                accumulator += sample[feature] * hidden_weights[feature + 1][neuron]
            index = accumulator // SCALE
            if not 0 <= index < len(sigmoid):
                raise ValueError(
                    f"Sample {sample_number}, hidden neuron {neuron + 1}: "
                    f"sigmoid index {index} is outside 0..255"
                )
            hidden.append(sigmoid[index])

        # Linear output layer: no sigmoid after this weighted sum.
        accumulator = output_weights[0] * SCALE
        for neuron in range(HIDDEN_NEURONS):
            accumulator += hidden[neuron] * output_weights[neuron + 1]
        output = accumulator // SCALE
        if not 0 <= output < SCALE:
            raise ValueError(
                f"Sample {sample_number}: output {output} does not fit unsigned 0.8; "
                "no silent clipping or wrapping is performed"
            )
        results.append(output)
        labels.append(int(output >= THRESHOLD))
    return results, labels


def write_column(path, values):
    with path.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerows([value] for value in values)


def main():
    software_dir = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--input-dir", type=Path,
        default=software_dir.parent / "2.6 Starter Fixed" / "2.6 Starter Fixed",
    )
    parser.add_argument("--output-dir", type=Path, default=software_dir)
    args = parser.parse_args()

    samples = read_matrix(args.input_dir / "X.csv", FEATURES)
    hidden_weights = read_matrix(
        args.input_dir / "w_hid.csv", HIDDEN_NEURONS, FEATURES + 1
    )
    output_weights = [
        row[0] for row in read_matrix(
            args.input_dir / "w_out.csv", 1, HIDDEN_NEURONS + 1
        )
    ]
    sigmoid = read_matrix(args.input_dir / "sigmoid.csv", SCALE, 1)[0]
    results, labels = infer(samples, hidden_weights, output_weights, sigmoid)

    args.output_dir.mkdir(parents=True, exist_ok=True)
    result_path = args.output_dir / "result.csv"
    label_path = args.output_dir / "labels_fromSW.csv"
    write_column(result_path, results)
    write_column(label_path, labels)
    print(f"Processed {len(samples)} samples; encoded output range: {min(results)}..{max(results)}")
    print(f"Predicted labels: {labels.count(0)} zeros, {labels.count(1)} ones")
    print(f"Saved: {result_path}")
    print(f"Saved: {label_path}")


if __name__ == "__main__":
    main()
