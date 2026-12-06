# P0 reference for P1 hidden parallelization

P1 comparison baseline = **Vitis HLS 2024.2 `mlp_baseline`**, Vivado IP flow, `xc7z020-clg400-1`, 10 ns. This is **not** the old 2022.1 report or the old `P0-baseline` Git tag's generated report.

The complete P0 measurements and archived evidence are in [../../P0_baseline/metrics.md](../../P0_baseline/metrics.md) and [../../P0_baseline/reports/](../../P0_baseline/reports/).

| Metric | P0 |
|---|---:|
| Hidden trip count | 128 = 64 samples × 2 neurons |
| Hidden achieved II | 1 per neuron job |
| Hidden iteration latency | 7 cycles |
| Hidden loop latency | 133 cycles |
| Hidden module latency | 135 cycles |
| Hidden multiplication paths | 7 = 4 DSP MAC + 3 fabric multipliers |
| Hidden DSP | 4 |
| Top estimated clock | 6.952 ns |
| Top LUT / FF / DSP / BRAM_18K | 2250 / 1123 / 5 / 3 |

The source-input SHA-256 values in `P0_source_sha256.txt` were captured before the P1A pragma was added. Hashes normalize CRLF to LF and cover design, testbench, and test data files.
