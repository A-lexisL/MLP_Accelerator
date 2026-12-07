# P2A accelerator report

## Architecture

P2A retains hidden-neuron parallelism and connects the hidden and output tasks through a depth-2, 16-bit FIFO. DATAFLOW overlaps the two stages sample by sample; the reported MLP batch compute latency is 87 cycles.

The network is 7-2-1 with unsigned 8-bit encodings, a 19-bit accumulator, sigmoid lookup in the hidden layer and a final threshold of 128. The AXI-Lite wrapper retains weights and input across serial LOAD_WEIGHTS, LOAD_INPUT and RUN commands.

## HLS results

Vitis HLS 2024.2; `xc7z020-clg400-1`; target period 10 ns; top `mlp_wrapper`. C Simulation and Verilog Co-Simulation both pass.

| Metric | Value |
|---|---:|
| Estimated clock period | 6.952 ns |
| Hidden-loop latency | 70 cycles |
| Output-loop latency | 69 cycles |
| Achieved hidden / output II | 1 / 1 |
| Estimated LUT / FF | 2161 / 1300 |
| Estimated DSP / BRAM_18K | 12 / 2 |

## Vivado synthesis and implementation

Vivado 2022.1.2; Arty Z7-20; PL clock 100 MHz. All variants use the same PS configuration, connections, address assignment and run strategies.

| Scope / stage | LUT | FF | DSP | RAMB36 | RAMB18 |
|---|---:|---:|---:|---:|---:|
| Whole system / synth | 1223 | 1226 | 16 | 1 | 1 |
| MLP IP / synth | 759 | 624 | 16 | 1 | 1 |
| Whole system / impl | 1029 | 1125 | 16 | 1 | 1 |
| MLP IP / impl | 630 | 626 | 16 | 1 | 1 |

Routed setup WNS is 1.308 ns and hold WHS is 0.033 ns. Setup, hold and pulse-width failing endpoints are all zero; routing errors are zero. The 100 MHz timing constraints are met. Implementation counts are post-route; BRAM_18K equivalents equal `2 * RAMB36 + RAMB18`.

The raw synthesis reports are in `synth/`; raw implementation reports are in `impl/`. `utilization_hierarchical.rpt` separates the MLP IP from system overhead. HLS resource figures are estimates; Vivado figures reflect RTL mapping and optimization.

## Board results

CPU 650 MHz; PL 100 MHz; ARM optimization `-O2`. All 64 labels pass in each warmup and measured batch. Each timing test contains 1000 batches.

| Test | Mean (us) | Min (us) | Max (us) |
|---|---:|---:|---:|
| RUN | 1.694 | 1.671 | 1.800 |
| Input to output | 33.525 | 33.523 | 33.742 |

RUN includes ARM command and polling overhead. Full measurement boundaries, raw timer counts and captured UART output are recorded in `../arm_performance.md`.

## Placement

![P2A device placement](images/utilization.png)

The device view shows physical placement; the tables above provide quantitative resource counts.
