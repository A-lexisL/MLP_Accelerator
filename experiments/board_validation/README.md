# P0 / P1A / P2A / P3 comparison report

The P0/P1A/P2A packaged Vitis HLS 2024.2 IPs were synthesized, implemented and benchmarked using Vivado/Vitis 2022.1.2 on Arty Z7-20. Their PL clock is 100 MHz and Cortex-A9 clock is 650 MHz; those three variants share the PS configuration, AXI-Lite interface, address `0x40000000`, C benchmark, BSP, dataset and `-O2` compilation. P3 was implemented and functionally board-validated using Vivado/Vitis 2024.2 with a substantially different DDR interface.

## Designs

| Version | Architecture | Detailed report |
|---|---|---|
| P0 | Sequential hidden and output layers; baseline neuron loop | [P0](P0/report.md) |
| P1A | Both hidden neurons unrolled in parallel | [P1A](P1A/report.md) |
| P2A | P1A parallelism plus FIFO-connected hidden/output DATAFLOW | [P2A](P2A/report.md) |
| P3 | P2A compute architecture plus `m_axi` DDR access and ping-pong chunk buffering | [P3](P3/report.md) |

## HLS comparison

P0/P1A/P2A pass C Simulation and Verilog Co-Simulation. The 2024.2 P0 already achieves hidden-loop II=1 through automatic storage mapping. P1A changes the iteration from one neuron to one complete sample; P2A overlaps the layers. P3 values below are sourced specifically from the [chunk-16 HLS reports](../P3_chunk_sweep/chunk_16/reports/mlp_maxi_wrapper_csynth.rpt) and [Verilog CoSim report](../P3_chunk_sweep/chunk_16/reports/mlp_maxi_wrapper_cosim.rpt), not from a board-XSA-specific HLS report. Chunk-16 C Simulation and Verilog Co-Simulation both pass.

| Version | Hidden loop (cycles) | Output loop (cycles) | Estimated LUT | FF | DSP | BRAM_18K |
|---|---:|---:|---:|---:|---:|---:|
| P0 | 133 | 69 | 2250 | 1123 | 5 | 3 |
| P1A | 69 | 69 | 2330 | 1380 | 9 | 2 |
| P2A | 70 | 69 | 2161 | 1300 | 12 | 2 |
| P3 (chunk 16) | 22 max per chunk | 20 max per chunk | 6324 | 3464 | 12 | 4 |

The hidden/output stages are sequential in P0/P1A and overlapped in P2A. P2A reports an 87-cycle MLP batch compute latency. P3's hidden/output loops have II=1 and a variable trip count of 0–16; their 22/20-cycle maximum latencies are **per chunk**, whereas P0–P2A loop latencies are for 64 samples. P3's top-level maximum latency is a loose HLS bound, so no comparable 64-sample HLS batch latency is claimed. HLS figures are estimates; the implemented counts below are measured from Vivado reports. The chunk-16 release RTL matches the integrated Vivado IP.

## Vivado implementation comparison

Counts below are for the MLP IP hierarchy after routing. Each per-version report also records whole-system and synthesis counts.

| Version | LUT | FF | DSP | RAMB36 | RAMB18 | WNS (ns) | WHS (ns) |
|---|---:|---:|---:|---:|---:|---:|---:|
| P0 | 637 | 470 | 9 | 1 | 2 | 2.088 | 0.043 |
| P1A | 720 | 677 | 16 | 1 | 1 | 1.688 | 0.068 |
| P2A | 630 | 626 | 16 | 1 | 1 | 1.308 | 0.033 |
| P3 | 2823 | 3620 | 14 | 0 | 3 | 1.237 | 0.015 |

All implementations meet the 100 MHz constraint with zero setup/hold failing endpoints and zero routing errors. P1A increases arithmetic parallelism and DSP use. P2A reduces LUT and register use relative to P1A while retaining 16 DSP blocks. P3 values come from Vivado 2024.2, whereas P0/P1A/P2A values come from 2022.1.2. P3 adds AXI master DDR access, HP/DDR interconnect and SmartConnect overhead, plus ping-pong buffers/control; whole-system resource changes are not a pure compute-core comparison. See each detailed report for whole-system figures.

## ARM performance comparison

All labels pass. Each result is the mean of 1000 batches of 64 samples after 5 warmup batches. RUN includes ARM submission, polling and status read; P0–P2A add AXI-Lite transfers and LOAD_INPUT for the complete batch. P3 RUN includes DDR traffic and its batch adds CPU copies and cache maintenance. See [ARM performance](arm_performance.md) for measurement details and the P0–P2A UART transcripts.

| Version | RUN (us) | RUN speedup | Input to output (us) | Batch throughput (Msamples/s) |
|---|---:|---:|---:|---:|
| P0 | 2.951 | 1.000x | 34.707 | 1.844 |
| P1A | 2.321 | 1.271x | 34.107 | 1.876 |
| P2A | 1.694 | 1.742x | 33.525 | 1.909 |
| P3 | 8.250 | 0.358x | 10.403 | 6.152 |

P2A achieves a 1.742x PS-observed RUN speedup over P0, while complete batch latency decreases by 3.40%. AXI-Lite transfer and input-commit overhead account for most of the complete transaction.

## P3 board validation

P3's Vitis 2024.2 capture on Arty Z7-20 reports `BOARD VALIDATION PASS: samples=64 mismatches=0`: 64 Cortex-A9-controlled DDR input/output predictions matched the expected labels. Watch the [P3 board demonstration](P3/video/demo.mp4). The timing table uses [benchmark totals](P3/benchmark_summary.txt) from the submission checklist. The shorter batch and longer RUN reflect different transfer boundaries and toolchains. See [P3 board report](P3/report.md) and its [validation image](P3/img/board_validation.png).

## Placement comparison

| P0 | P1A | P2A | P3 |
|---|---|---|---|
| ![P0 placement](P0/images/utilization.png) | ![P1A placement](P1A/images/utilization.png) | ![P2A placement](P2A/images/utilization.png) | ![P3 placement](P3/img/utilization.png) |

The device views illustrate physical placement. Quantitative comparisons use the reported resource counts.
