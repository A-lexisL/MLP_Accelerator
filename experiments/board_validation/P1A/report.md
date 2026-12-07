# P1A accelerator report

## Architecture

P1A unrolls the two-neuron hidden loop. Both hidden neurons of a sample execute in parallel; the output layer still follows the completed hidden batch.

The network is 7-2-1 with unsigned 8-bit encodings, a 19-bit accumulator, sigmoid lookup in the hidden layer and a final threshold of 128. The AXI-Lite wrapper retains weights and input across serial LOAD_WEIGHTS, LOAD_INPUT and RUN commands.

## HLS results

Vitis HLS 2024.2; `xc7z020-clg400-1`; target period 10 ns; top `mlp_wrapper`. C Simulation and Verilog Co-Simulation both pass.

| Metric | Value |
|---|---:|
| Estimated clock period | 6.952 ns |
| Hidden-loop latency | 69 cycles |
| Output-loop latency | 69 cycles |
| Achieved hidden / output II | 1 / 1 |
| Estimated LUT / FF | 2330 / 1380 |
| Estimated DSP / BRAM_18K | 9 / 2 |

## Vivado synthesis and implementation

Vivado 2022.1.2; Arty Z7-20; PL clock 100 MHz. All variants use the same PS configuration, connections, address assignment and run strategies.

| Scope / stage | LUT | FF | DSP | RAMB36 | RAMB18 |
|---|---:|---:|---:|---:|---:|
| Whole system / synth | 1381 | 1279 | 16 | 1 | 1 |
| MLP IP / synth | 917 | 677 | 16 | 1 | 1 |
| Whole system / impl | 1119 | 1176 | 16 | 1 | 1 |
| MLP IP / impl | 720 | 677 | 16 | 1 | 1 |

Routed setup WNS is 1.688 ns and hold WHS is 0.068 ns. Setup, hold and pulse-width failing endpoints are all zero; routing errors are zero. The 100 MHz timing constraints are met. Implementation counts are post-route; BRAM_18K equivalents equal `2 * RAMB36 + RAMB18`.

The raw synthesis reports are in `synth/`; raw implementation reports are in `impl/`. `utilization_hierarchical.rpt` separates the MLP IP from system overhead. HLS resource figures are estimates; Vivado figures reflect RTL mapping and optimization.

## Board results

CPU 650 MHz; PL 100 MHz; ARM optimization `-O2`. All 64 labels pass in each warmup and measured batch. Each timing test contains 1000 batches.

| Test | Mean (us) | Min (us) | Max (us) |
|---|---:|---:|---:|
| RUN | 2.321 | 2.302 | 2.342 |
| Input to output | 34.107 | 34.055 | 34.422 |

RUN includes ARM command and polling overhead. Full measurement boundaries, raw timer counts and captured UART output are recorded in `../arm_performance.md`.

## Placement

![P1A device placement](images/utilization.png)

The device view shows physical placement; the tables above provide quantitative resource counts.
