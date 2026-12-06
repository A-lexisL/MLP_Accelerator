# P2A Remove Hidden-Matrix Barrier

Measured by Vitis HLS 2024.2 synthesis and Verilog/XSIM CoSim. P1 is the selected P1A. All latency values are cycles. HLS timing is an estimate, not routed timing.

## Functional

- C Simulation: **PASS**, zero errors and testbench PASS
- RTL Co-Simulation: **PASS**, Verilog/XSIM and C post-check
- Mismatch Count: **0**, CSim and CoSim post-check
- Output Samples: **64 per RUN** by loop bounds; CSim and CoSim testbench check two labeled 64-sample RUNs and one 64-sample bias-only RUN

## Architecture

- Parent: Hidden(all 64) → `hidden_matrix[64][2]` → Output(all 64)
- P2A: Hidden(sample n) → depth-2 `hls::stream<hidden_pair>` → Output(sample n)
- DATAFLOW recognized: **yes**, synthesis extracts `mlp_1st_layer_2d` and `mlp_2nd_layer_2d` as two processes
- Concurrent execution: **yes structurally**, because `mlp` is reported as dataflow with two processes and a FIFO; CoSim PASS with no deadlock; per-process occupancy timeline remains a GUI screenshot
- `hidden_matrix` removed: **yes** from source and synthesized memory list
- FIFO transactions: source writes 64 and reads 64 per RUN, each 16-bit pair (`h0`,`h1`) in sample order; CoSim PASS and wrapper post-check confirms the resulting outputs

## Stage Performance

| Metric | Parent P1 | P2A |
|---|---:|---:|
| Hidden trip count | 64 | 64 |
| Hidden II | 1 | 1 |
| Hidden iteration latency | 7 | 8 |
| Hidden loop latency | 69 | 70 |
| Hidden module latency | 71 | 81 |
| Output trip count | 64 | 64 |
| Output II | 1 | 1 |
| Output iteration latency | 7 | 7 |
| Output loop latency | 69 | 69 |
| Output module latency | 71 | 74 |
| Hidden multiplication paths | 14 = 8 DSP MAC + 6 LUT | 14 = 10 DSP MAC + 4 LUT |

## System Performance

| Metric | Parent P1 | P2A |
|---|---:|---:|
| First result latency | unavailable from P1 synthesis | not reported as a per-sample number; capture GUI trace if required |
| Batch compute latency | ~142 (71 hidden + 71 output, sequential estimate) | 87 (`mlp` dataflow report) |
| Steady-state samples/cycle | 1 per stage; stages sequential by batch | 1 sample/cycle within overlapped stages, and CoSim PASS without deadlock |
| Top max latency | 454 (input-load path dominates) | 453 (input-load path dominates) |
| RUN latency, transaction 5 / 6 / 8 | 1206 / 608 / 621 | 1150 / 552 / 565 (each -56) |
| CoSim total execution cycles | 5325 | 5157 (-168) |

The 142-cycle P1 figure is an additive estimate from two sequential function reports, while 87 is a direct P2A `mlp` report. Estimated compute reduction is ~55 cycles, ~39%; matching CoSim transactions confirm each of three valid RUN commands is 56 cycles faster. The test total drops by 168 cycles.

## Intermediate Storage

| Metric | Parent P1 | P2A |
|---|---|---|
| Type | two-bank `hidden_matrix` | `hidden_pair` FIFO, shift registers |
| Depth | 2 × 64 × 8-bit | 2 × 16-bit |
| BRAM | 0 | 0 |
| LUTRAM | distributed storage; exact count unavailable | no LUTRAM reported for FIFO |
| FF | two memory banks account for 16 FF in P1 top memory table; other controls separate | FIFO 99 FF |

## Resources and Timing

| Metric | Parent P1 | P2A |
|---|---:|---:|
| LUT | 2330 | 2161 (-169) |
| FF | 1380 | 1300 (-80) |
| DSP | 9 | 12 (+3) |
| BRAM | 2 | 2 (unchanged) |
| Estimated clock | 6.952 ns | 6.952 ns |
| Slack | 0.35 ns | 0.35 ns |
| 10 ns HLS timing met | yes | yes |

The FIFO itself uses 99 FF; total LUT/FF still decrease because the batch buffer and related logic disappear. No routed implementation was run.

## RTL Co-Simulation

| Metric | Parent P1 | P2A |
|---|---:|---:|
| Verilog | Pass | **Pass** |
| Latency min / avg / max | 477 / 685 / 1206 | **477 / 670 / 1150** |
| Interval min / avg / max | 255 / 484 / 984 | **255 / 468 / 928** |
| Total execution cycles | 5325 | **5157** |
| Valid RUN transaction latency | 1206 / 608 / 621 | **1150 / 552 / 565** |

The testbench invokes three valid RUN commands (transactions 5, 6, 8) and checks two batches against 64 labels plus 64 outputs from a bias-only weight reload. The Verilog simulation completed 11 wrapper transactions and the C post-check printed PASS, so no output mismatch or sample reorder was observed at the wrapper boundary. Internal first-result latency and exact FIFO occupancy are not reported numerically here; capture the Dataflow Viewer trace if needed.
