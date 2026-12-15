# P3 accelerator report

## Architecture

P3 keeps P2A's two-neuron hidden parallelism and FIFO-connected hidden/output DATAFLOW. The `mlp_maxi_wrapper` replaces the AXI-Lite bulk input/output path with separate `m_axi` input and output interfaces to PS DDR. Cortex-A9 software supplies DDR pointers and a sample count; command, pointers, sample count and weight windows remain AXI-Lite controlled. Weights are loaded once into persistent local storage.

The wrapper loads sequential input chunks into alternating local buffers A/B. Its DATAFLOW region overlaps loading the next chunk with computing and storing the current chunk. Within each chunk, the hidden and output stages remain connected by a `hidden_pair` stream. Both stages use pipelined sample loops. `valid_sample_count` limits load, compute and store for a short final chunk; the same compute path handles that tail. The 7-2-1 network, unsigned 8-bit data and threshold behavior are retained.

## Build identity

The board configuration uses `MLP_CHUNK_SIZE=16`. See the [Vivado design](../../../vivado/p3/README.md), [XSA and ELF](hardware/) and [ARM application](../../../software/arm/p3/README.md).

Verify the archived handoff from the repository root with `sha256sum -c experiments/board_validation/P3/SHA256SUMS`.

## HLS results

The HLS comparison below comes from [`../../P3_chunk_sweep/chunk_16/reports/mlp_maxi_wrapper_csynth.rpt`](../../P3_chunk_sweep/chunk_16/reports/mlp_maxi_wrapper_csynth.rpt), the corresponding hidden/output loop reports, and the [Verilog CoSim report](../../P3_chunk_sweep/chunk_16/reports/mlp_maxi_wrapper_cosim.rpt). This is the **chunk-16 HLS experiment**, not a separately retained HLS report for the board XSA. Its top is `mlp_maxi_wrapper`, target is `xc7z020-clg400-1`, and tool version is Vitis HLS 2024.2. C Simulation and Verilog Co-Simulation pass with zero testbench mismatches.

| Metric | Chunk-16 HLS value |
|---|---:|
| Target / estimated clock | 10.00 / 7.300 ns |
| Hidden / output loop achieved II | 1 / 1 |
| Hidden / output loop maximum latency | 22 / 20 cycles per chunk |
| Hidden / output loop trip count | 0–16 / 0–16 |
| Estimated LUT / FF | 6324 / 3464 |
| Estimated DSP / BRAM_18K | 12 / 4 |

The top report's maximum latency is `34,628,173,954` cycles because the variable sample count produces a very loose bound; it is **not** a measured 64-sample batch latency. The loop latencies above describe at most one 16-sample chunk and cannot be compared directly with P0–P2A's 64-sample loop latencies. The chunk-16 CoSim report records Verilog PASS, latency min/avg/max **42/177/669 cycles** and total execution **1895 cycles** for its multi-transaction testbench; those figures are likewise not a single 64-sample board RUN timing. The archived chunk-16 IP and integrated Vivado IP have matching RTL and different packaging metadata.

## Vivado synthesis and implementation

Vivado 2024.2; Arty Z7-20; `clk_fpga_0` is constrained to 10.000 ns (100 MHz). Counts are from the stored utilization reports; the MLP IP row is the `mlp_maxi_wrapper_0` hierarchy, including its AXI and buffering logic.

| Scope / stage | LUT | FF | DSP | RAMB36 | RAMB18 |
|---|---:|---:|---:|---:|---:|
| Whole system / synth | 7687 | 8006 | 14 | 0 | 3 |
| MLP IP / synth | 3117 | 3620 | 14 | 0 | 3 |
| Whole system / impl | 5867 | 6584 | 14 | 0 | 3 |
| MLP IP / impl | 2823 | 3620 | 14 | 0 | 3 |

Post-route WNS is **1.237 ns** and WHS is **0.015 ns**. Setup, hold and pulse-width failing endpoints are all zero; the timing report says all user constraints are met. The route-status report lists 10,922 fully routed nets and zero routing errors. The DRC report lists 20 warnings, mainly DSP input/multiplier pipelining and slice pairing; it lists no errors. The bus-skew report says **no bus skew constraints**, so it provides no bus-skew pass/fail measurement.

P0/P1A/P2A board implementations used Vivado/Vitis 2022.1.2; P3 uses 2024.2. P3 also adds AXI master DDR access, HP/DDR interconnect, ping-pong storage and control. Consequently, direct post-implementation resource/timing comparisons need caution: whole-system changes cannot be assigned solely to the MLP compute datapath. BRAM_18K equivalents equal `2 * RAMB36 + RAMB18`.

## Board results

The stored Vitis 2024.2 screenshot shows the Arty Z7-20 Cortex-A9 application reading back predictions for the 64-sample test and ending with:

```text
BOARD VALIDATION PASS: samples=64 mismatches=0
```

All 64 predictions matched the expected labels. The [board demonstration](video/demo.mp4) is the archived recording of the experiment. The [validation screenshot](img/board_validation.png) shows the correctness result. The timing table uses [benchmark totals](benchmark_summary.txt) from the submission checklist.

### ARM benchmark

Five warmups precede 1000 batches per test at 64 samples per batch. Mean microseconds equal total ticks divided by 325,000. Throughput in Msamples/s equals 64 divided by that mean.

| Test | Total ticks | Mean (us) | Throughput (Msamples/s) |
|---|---:|---:|---:|
| run_ps_observed | 2,681,351 | 8.250 | 7.757 |
| batch_input_to_output | 3,381,028 | 10.403 | 6.152 |

RUN includes PL DDR reads and writes. The batch adds CPU input copy, cache maintenance and CPU output copy. Both exclude UART, label checks and weight setup. See [timing boundaries](../../../software/arm/p3/README.md#timing-boundaries).

## Placement / Images

![P3 device placement](img/utilization.png)

![P3 board validation in Vitis serial monitor](img/board_validation.png)

The device image shows placement; the board image is the captured correctness evidence. Quantitative utilization and timing come from `synth/` and `impl/`.
