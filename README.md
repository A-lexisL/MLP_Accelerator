# MLP_Accelerator

Fixed-point 7-2-1 MLP inference on the Arty Z7-20. Each batch contains 64 samples with seven features; the accelerator returns 64 binary labels. Features and weights use unsigned 8-bit /256 encoding. The hidden layer uses a sigmoid lookup; the output layer uses a linear score and threshold 128.

## Directory layout

- `compute/`: Shared MLP compute core, including the chunk compute function used by P3.
- `wrapper/`: Persistent AXI-Lite wrapper and P3 AXI-master DDR wrapper.
- `tests/`: HLS testbenches, CSV data, `.inc` initializers and sigmoid table.
- `hls/`: Per-variant P0/P1A/P2A source trees, HLS build script and P3 chunk-sweep runner.
- `software/`: Python numerical reference and ARM applications; `software/arm/p3/` contains the P3 UART application and PC sender.
- `vivado/`: PS/PL block designs and synthesis, implementation, report and hardware-export scripts.
- `SOFT/`: ARM-only implementation, UART client, platform, build instructions and measured results.
- `experiments/`: HLS reports, packaged IPs, Vivado reports, board measurements and P3 hardware/demo files.

## AXI-Lite wrapper

`mlp_wrapper` is the P0/P1A/P2A top-level function. It stores one committed input batch and one weight set in static internal buffers. The argument arrays are transfer windows; each load command copies the selected data into its owned buffer. Weights and inputs remain available until reloaded or reset.

| Command | Value | Operation |
| --- | --- | --- |
| `MLP_GET_STATUS` | 0 | Return the current readiness flags. |
| `MLP_LOAD_WEIGHTS` | 1 | Commit the `2x8` and `1x3` weight matrices; invalidate old results. |
| `MLP_LOAD_INPUT` | 2 | Commit the `64x7` input matrix; invalidate old results. |
| `MLP_RUN` | 3 | Infer from committed data and write 64 labels. Both readiness flags must be set. |

The return value is a bitmask: weights ready `0x01`, input ready `0x02`, output valid `0x04`, configuration missing `0x08`, and invalid command `0x10`. Error bits describe the current command. Hardware reset clears the three validity flags. Busy and command completion use the generated `ap_idle` and `ap_done` controls.

ARM submits one command at a time with auto-restart disabled. Write the transfer windows, set the command and start the IP, wait for completion, then read the returned status. Read valid results before reloading data or starting another inference. The same committed batch can be run again without another load.

P3 uses `mlp_maxi_wrapper`: weights remain persistent, while each RUN reads input from DDR and writes labels to DDR through separate AXI-master ports. Its on-chip ping-pong buffers overlap loading the next chunk with computing and storing the current chunk. The integrated board design uses 16 samples per chunk.

## Experiments and IP packages

| Experiment | Architecture | IP package |
|---|---|---|
| [P0 baseline](experiments/P0_baseline/README.md) | Pipelined neuron jobs; sequential layers | [P0 ZIP](<experiments/P0_baseline/IP package/mlp_wrapper.zip>) |
| [P1A hidden parallel](experiments/P1_hidden_parallel/README.md) | Two parallel hidden neurons per sample | [P1A ZIP](<experiments/P1_hidden_parallel/IP package/mlp_wrapper.zip>) |
| [P2A layer dataflow](experiments/P2_hidden_output_dataflow/README.md) | FIFO-connected hidden and output stages | [P2A ZIP](<experiments/P2_hidden_output_dataflow/IP package/mlp_wrapper.zip>) |
| [P3 DDR and chunk sweep](experiments/P3_chunk_sweep/README.md) | AXI-master DDR access and ping-pong chunks | [HLS ZIP](<experiments/P3_chunk_sweep/chunk_16/IP package/mlp_maxi_wrapper.zip>), [Vivado IP ZIP](<experiments/P3_chunk_sweep/chunk_16/IP package/vivado_user_ip.zip>) |

All HLS packages use Vitis HLS 2024.2, `xc7z020-clg400-1` and a 10 ns target. P0/P1A/P2A share `xilinx.com:hls:mlp_wrapper:1.0`; use one variant per Vivado project. Their board implementations use Vivado/Vitis 2022.1.2. P3 uses Vivado/Vitis 2024.2; its tested block design uses the supplied `xilinx.com:user:mlp_maxi_wrapper:1.0` package.

## Board validation

The [comparison report](experiments/board_validation/README.md) covers all four hardware variants. [ARM performance](experiments/board_validation/arm_performance.md) records timings, and each version has a detailed report and raw Vivado reports.

`software/arm/` contains the common P0/P1A/P2A benchmark. [P3 ARM and UART](software/arm/p3/README.md) describes the serial-input application and timing boundaries. The [P3 board report](experiments/board_validation/P3/report.md) links the tested XSA, ELF and [demonstration video](experiments/board_validation/P3/video/demo.mp4).

## ARM SOFT baseline

See [SOFT](SOFT/README.md) for the ARM-only implementation, UART client, platform handoff, reproduction steps and measured results.

## Reproduction

Follow [REPRODUCING.md](REPRODUCING.md) for HLS simulation, synthesis, IP export, Vivado builds and ARM setup. Build outputs are stored outside this repository; the submitted experiment results remain under `experiments/`.
