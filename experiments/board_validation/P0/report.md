# P0 accelerator report

## Architecture

The baseline processes the two hidden neurons as separate flattened-loop iterations. Hidden and output layers execute sequentially through a batch-sized hidden matrix.

The network is 7-2-1 with unsigned 8-bit encodings, a 19-bit accumulator, sigmoid lookup in the hidden layer and a final threshold of 128. The AXI-Lite wrapper retains weights and input across serial LOAD_WEIGHTS, LOAD_INPUT and RUN commands.

## HLS results

Vitis HLS 2024.2; `xc7z020-clg400-1`; target period 10 ns; top `mlp_wrapper`. C Simulation and Verilog Co-Simulation both pass.

| Metric | Value |
|---|---:|
| Estimated clock period | 6.952 ns |
| Hidden-loop latency | 133 cycles |
| Output-loop latency | 69 cycles |
| Achieved hidden / output II | 1 / 1 |
| Estimated LUT / FF | 2250 / 1123 |
| Estimated DSP / BRAM_18K | 5 / 3 |

## Vivado synthesis and implementation

Vivado 2022.1.2; Arty Z7-20; PL clock 100 MHz. All variants use the same PS configuration, connections, address assignment and run strategies.

| Scope / stage | LUT | FF | DSP | RAMB36 | RAMB18 |
|---|---:|---:|---:|---:|---:|
| Whole system / synth | 1225 | 1072 | 9 | 1 | 2 |
| MLP IP / synth | 761 | 470 | 9 | 1 | 2 |
| Whole system / impl | 1036 | 969 | 9 | 1 | 2 |
| MLP IP / impl | 637 | 470 | 9 | 1 | 2 |

Routed setup WNS is 2.088 ns and hold WHS is 0.043 ns. Setup, hold and pulse-width failing endpoints are all zero; routing errors are zero. The 100 MHz timing constraints are met. Implementation counts are post-route; BRAM_18K equivalents equal `2 * RAMB36 + RAMB18`.

The raw synthesis reports are in `synth/`; raw implementation reports are in `impl/`. `utilization_hierarchical.rpt` separates the MLP IP from system overhead. HLS resource figures are estimates; Vivado figures reflect RTL mapping and optimization.

## Board results

CPU 650 MHz; PL 100 MHz; ARM optimization `-O2`. All 64 labels pass in each warmup and measured batch. Each timing test contains 1000 batches.

| Test | Mean (us) | Min (us) | Max (us) |
|---|---:|---:|---:|
| RUN | 2.951 | 2.929 | 2.963 |
| Input to output | 34.707 | 34.689 | 34.932 |

RUN includes ARM command and polling overhead. Full measurement boundaries, raw timer counts and captured UART output are recorded in `../arm_performance.md`.

## Placement

![P0 device placement](images/utilization.png)

The device view shows physical placement; the tables above provide quantitative resource counts.
