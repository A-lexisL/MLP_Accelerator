# P1A Metrics

Vitis HLS 2024.2, Vivado IP flow, `xc7z020-clg400-1`, target clock 10 ns, top `mlp_wrapper`. P0 is the 2024.2 `mlp_baseline` component; P1A is the independent `mlp_p1a` component. Latencies and intervals are cycles.

## Functional

- C Simulation: **PASS**, 0 errors
- RTL Co-Simulation: **PASS**, Verilog/XSIM and C post-check
- Accuracy: 64/64 labeled samples correct in each of two checked batches (100% against supplied labels); 64/64 bias-only reload outputs correct
- Mismatch Count: **0**
- Change: one `#pragma HLS UNROLL` on `MLP_1ST_LAYER_2D_INNER_LOOP`; no feature-loop, storage, or sigmoid directive added

## Hidden Layer

| Metric | P0 | P1A |
|---|---:|---:|
| Trip Count | 128 | 64 |
| Iteration Meaning | one sample × one neuron | one complete sample × both neurons |
| Iteration Latency | 7 | 7 |
| Target II | 1 | 1 |
| Achieved II | 1 | 1 |
| Loop Latency | 133 | 69 |
| Module Latency | 135 | 71 |
| DSP MAC | 4 | 8 |
| LUT Multipliers | 3 | 6 |
| Total Mult Paths | 7 | 14 |
| Module LUT | 495 | 677 |
| Module FF | 233 | 281 |
| Module DSP | 4 | 8 |
| Module BRAM_18K | 1 | 1 |
| Module Estimated Clock | 6.773 ns | 6.343 ns |
| Module Slack | 0.53 ns | 0.96 ns |

The 14 P1A paths are eight `mac_muladd` DSP instances and six `mul_8ns_8ns_16_1_1` fabric instances in the hidden-layer synthesis report. The feature loop already produced seven paths in P0; P1A's new contribution is duplicating the neuron datapath.

## Top Level

| Metric | P0 | P1A |
|---|---:|---:|
| Target Clock | 10 ns | 10 ns |
| Estimated Clock | 6.952 ns | 6.952 ns |
| Clock Uncertainty | 2.70 ns | 2.70 ns |
| Top Slack | 0.35 ns | 0.35 ns |
| Latency Min | 1 | 1 |
| Latency Max | 454 | 454 |
| LUT | 2250 | 2330 (+80) |
| FF | 1123 | 1380 (+257) |
| DSP | 5 | 9 (+4) |
| BRAM_18K | 3 | 2 (-1) |
| URAM | 0 | 0 |

The top-level maximum is dominated by the `MLP_LOAD_INPUT` copy path (452-cycle module); it is not an inference-only latency figure.

## Storage

| Object | P0 Mapping | P1A Mapping |
|---|---|---|
| stored_input | seven 8-bit × 64 `ram_1p` banks | seven 8-bit × 64 `ram_1p` banks |
| stored_weights1 | eight 8-bit × 2 `ram_1p` banks | eight 8-bit × 2 `ram_2p` banks, auto-inferred |
| stored_weights2 | scalar registers | scalar registers |
| hidden_matrix | one 8-bit × 128 `ram_2p`, 1 BRAM | two 8-bit × 64 `ram_1p` banks, distributed in FF/LUT; 0 BRAM |
| SIGMOID_TABLE | 256 × 8 `rom_1p`, 1 BRAM | 256 × 8 `rom_2p`, 1 BRAM, auto-inferred |

The generated storage names for input and weights were cross-checked with array shapes and copy-loop RTL connections. Achieved hidden II=1 and no port-conflict/II warning provide no basis for P1B/P1C.

## RTL Co-Simulation

| Metric | P0 | P1A |
|---|---:|---:|
| Verilog status | Pass | Pass |
| Latency Min | 477 | 477 |
| Latency Avg | 701 | 685 |
| Latency Max | 1262 | 1206 |
| Interval Min | 255 | 255 |
| Interval Avg | 501 | 484 |
| Interval Max | 1040 | 984 |
| Total Execution Cycles | 5493 | 5325 |

## Key Result

- Complete-sample initiation rate: P0 about **1 sample / 2 cycles**; P1A **1 sample / cycle** in the hidden loop, supported by trip count 64 and achieved II=1.
- Hidden loop latency: **133 → 69 cycles** (64 cycles fewer, about 48% lower).
- Resource cost: top-level **+80 LUT, +257 FF, +4 DSP, -1 BRAM_18K**. BRAM falls because `hidden_matrix` becomes distributed storage; `SIGMOID_TABLE` remains one BRAM.
- Timing effect: top HLS estimated clock stays **6.952 ns** under the 10 ns target. This is an HLS estimate, not routed implementation timing.
- Co-simulation total execution: **5493 → 5325 cycles**. The smaller whole-test improvement is consistent with unchanged command and input-copy work in the testbench.
