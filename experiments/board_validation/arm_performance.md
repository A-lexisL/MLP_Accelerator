# ARM C benchmark performance

P0/P1A/P2A use Arty Z7-20; Cortex-A9 650 MHz; PL 100 MHz; global timer 325 MHz; Vitis 2022.1 ARM GCC 11.2.0 with `-O2`. These three variants share the same C source, BSP, AXI-Lite register map and dataset.

## Measurement method

Weights are loaded once. Five warmup batches precede 1000 individually timed RUN batches and 1000 individually timed input-to-output batches. Every batch contains the same supplied 64 samples; all labels are checked after every batch.

For P0–P2A, RUN includes command submission, completion polling and status read with weights/input already committed. Input-to-output timing also includes writing 448 input bytes, LOAD_INPUT and reading 64 output labels. Label checks and UART printing are outside both timed regions. Weight setup, JTAG download and PC-to-board transfer are excluded.

Means use `total_ticks / (timer_hz * iterations)`, rather than the integer-rounded `mean_ns` field. Timer ticks are not PL clock cycles.

## Results

All captured batches passed the 64-label check.

| Version | Test | Mean (us) | Min (us) | Max (us) | Throughput (Msamples/s) |
|---|---|---:|---:|---:|---:|
| P0 | RUN | 2.951 | 2.929 | 2.963 | 21.689 |
| P0 | Input to output | 34.707 | 34.689 | 34.932 | 1.844 |
| P1A | RUN | 2.321 | 2.302 | 2.342 | 27.577 |
| P1A | Input to output | 34.107 | 34.055 | 34.422 | 1.876 |
| P2A | RUN | 1.694 | 1.671 | 1.800 | 37.783 |
| P2A | Input to output | 33.525 | 33.523 | 33.742 | 1.909 |
| P3 | RUN | 8.250 | — | — | 7.757 |
| P3 | Input to output | 10.403 | — | — | 6.152 |

P3 uses Vivado/Vitis 2024.2, the same clocks and a [separate ARM application](../../software/arm/p3/README.md). Its RUN includes PL DDR transfers. Batch timing adds input copy, flush, output invalidation and readback. The [P3 demo recording](P3/video/demo.mp4) accompanies the experiment. The [benchmark totals](P3/benchmark_summary.txt) support means and throughput. Dashes indicate unrecorded extrema. Compare the complete transactions with the interface and toolchain changes in mind.

## Analysis

P2A achieves a 1.742x PS-observed RUN speedup over P0. Complete batch latency decreases by 3.40%. Transfer and input-commit overhead dominate the complete AXI-Lite transaction.

## Captured UART output

### P0

```text
MLP P0 base=0x40000000
weight_setup_ticks=779 timer_hz=325000000
PASS: 64/64 labels in warmup and all measured batches
variant,test,iterations,batch_samples,timer_hz,total_ticks,min_ticks,max_ticks,mean_ns
P0,run_ps_observed,1000,64,325000000,958997,952,963,2947
P0,batch_input_to_output,1000,64,325000000,11279623,11274,11353,34704
```

### P1A

```text
MLP P1A base=0x40000000
weight_setup_ticks=785 timer_hz=325000000
PASS: 64/64 labels in warmup and all measured batches
variant,test,iterations,batch_samples,timer_hz,total_ticks,min_ticks,max_ticks,mean_ns
P1A,run_ps_observed,1000,64,325000000,754248,748,761,2320
P1A,batch_input_to_output,1000,64,325000000,11084920,11068,11187,34104
```

### P2A

```text
MLP P2A base=0x40000000
weight_setup_ticks=782 timer_hz=325000000
PASS: 64/64 labels in warmup and all measured batches
variant,test,iterations,batch_samples,timer_hz,total_ticks,min_ticks,max_ticks,mean_ns
P2A,run_ps_observed,1000,64,325000000,550518,543,585,1692
P2A,batch_input_to_output,1000,64,325000000,10895640,10895,10966,33523
```
