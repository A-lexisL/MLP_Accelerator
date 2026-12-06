# P0 Baseline Metrics

Vitis HLS 2024.2; `mlp_baseline`; Vivado IP flow; `xc7z020-clg400-1`. Values below are from the reports in `reports/`, generated on 2026-12-06. Latencies and intervals are clock cycles unless stated otherwise.

## Functional Verification

- C Simulation: **PASS** (`PASS: persistent input/weights, repeated inference and weight reload`; 0 errors)
- RTL Co-Simulation: **PASS** (Verilog/XSIM; C post-check PASS)
- Samples: 64 per inference batch; the testbench checks two batches against labels and 64 bias-only outputs after weight reload
- Correct: 64/64 labeled samples in each checked batch; no mismatches reported
- Accuracy: 100% against the supplied labels in both checked batches

## Top-Level HLS

| Metric | Value |
|---|---:|
| Target Clock | 10.00 ns |
| Estimated Clock | 6.952 ns |
| Clock Uncertainty | 2.70 ns |
| Latency Min | 1 |
| Latency Max | 454 |
| Interval Min | 2 |
| Interval Max | 455 |
| LUT | 2250 |
| FF | 1123 |
| DSP | 5 |
| BRAM_18K | 3 |
| URAM | 0 |

Top-level latency spans different `mlp_wrapper` commands; its maximum is not the latency of one inference alone.

## Hidden Layer

| Metric | Value |
|---|---:|
| Trip Count | 128 (flattened 64 × 2) |
| Iteration Latency | 7 |
| Target II | 1 |
| Achieved II | 1 |
| Loop Latency | 133 |
| Module Latency | 135 |
| Pipelined | yes |
| DSP MAC | 4 |
| LUT Multipliers | 3 |
| Total Multiplication Paths | 7 |
| Module FF | 233 |
| Module LUT | 495 |

The multiplication counts come from four DSP MAC instances and three `mul_8ns_8ns_16_1_1` fabric instances in the hidden-layer report.

## Output Layer

| Metric | Value |
|---|---:|
| Trip Count | 64 |
| Iteration Latency | 7 |
| Target II | 1 |
| Achieved II | 1 |
| Loop Latency | 69 |
| Module Latency | 71 |
| Pipelined | yes |
| DSP | 1 |
| LUT Multiplier | 1 |
| FF | 132 |
| LUT | 176 |

## Memory Mapping

| Object | Implementation / Interface | Banks / Ports | Notes |
|---|---|---|---|
| stored_input | 8-bit, depth-64 `ram_1p` arrays | 7 banks; 1 port per bank | Identified by 7 depth-64 arrays and RTL input-copy connections; no BRAM charged to these arrays |
| stored_weights1 | 8-bit, depth-2 `ram_1p` arrays | 8 banks; 1 port per bank | Identified by 8 depth-2 arrays and RTL weight-copy connections; no BRAM charged to these arrays |
| stored_weights2 | scalar registers after flattening | 3 values; RAM ports not applicable | RTL weight-copy signals; absent from the storage table |
| hidden_matrix | `ram_2p` / `hidden_matrix_RAM_AUTO_1R1W` | 1 bank; 1 read + 1 write | 8-bit × 128, 1 BRAM_18K |
| SIGMOID_TABLE | `rom_1p` | 1 bank; 1 read port | 8-bit × 256, 1 BRAM_18K |

The HLS storage table gives generic generated names for `stored_input` and `stored_weights1`; their mapping above is cross-checked against generated RTL connections. These single-port banks did not prevent the reported hidden-layer II of 1.

## RTL Co-Simulation

| Metric | Value |
|---|---:|
| Simulator | XSIM, Verilog |
| Status | Pass |
| Latency Min | 477 |
| Latency Avg | 701 |
| Latency Max | 1262 |
| Interval Min | 255 |
| Interval Avg | 501 |
| Interval Max | 1040 |
| Total Execution Cycles | 5493 |
