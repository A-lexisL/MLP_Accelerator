# P3 UART demonstration and ARM benchmark

[main.c](main.c) is the final application used for both the UART demonstration and the P3 timing benchmark. Only include paths changed during archiving. The serial dataset contains the same 64 × 7 values as tests/X.inc.

## Build or load

1. Use Vitis Unified IDE 2024.2 on Arty Z7-20. Create a Platform from [MLP_PingPong_ArtyZ7.xsa](../../../experiments/board_validation/P3/hardware/MLP_PingPong_ArtyZ7.xsa), select standalone and ps7_cortexa9_0, then build it.
2. Create an Empty Application on standalone_ps7_cortexa9_0 in a fresh workspace outside Git. From this directory run `python build.py C:/build/ws/mlp_pingpong_app`. This stages the includes and preserves the template linker and compiler settings as .orig files. Refresh and Build in Vitis. Compile main.c and ip/xmlp_maxi_wrapper.c with GCC `-O2`. The IP package's _sinit.c is reference only. The application initializes the driver directly.
3. Alternatively, select the [tested ELF](../../../experiments/board_validation/P3/hardware/mlp_pingpong_app.elf) in the hardware launch configuration. Use PS initialization and the bitstream from the matching XSA. Prepare the PC sender before starting the CPU.

## Serial run

Close Vitis Serial Monitor and other COM clients. From this directory run the following with the board port substituted for COM6.

```bat
python -m pip install -r requirements.txt
python send_p3_dataset.py --port COM6
```

Launch on Cortex-A9. The sender waits for the ARM prompt at 115200 baud. Answer y to send X_serial.txt. Check the 64 predictions, the warmup and measured-batch PASS line and both CSV rows. Press Ctrl+C after the last row. See the [recorded board demo](../../../experiments/board_validation/P3/video/demo.mp4) and [historical totals](../../../experiments/board_validation/P3/benchmark_summary.txt). Save each new run separately, including startup and both CSV rows.

## Timing boundaries

The Cortex-A9 runs at 650 MHz and PL at 100 MHz. bench_get_time reads the 325 MHz Global Timer through MMIO with an upper/lower/upper consistency check. The application flushes both DDR buffers initially and loads weights once. An untimed prediction pass precedes five warmups and 1000 batches of 64 per test.

| Between bench_get_time calls | run_ps_observed | batch_input_to_output |
|---|---|---|
| Copy received data to DDR and flush input cache | Outside | Inside |
| RUN command, hardware DDR access, polling and status | Inside | Inside |
| Invalidate output cache and read predictions | Outside | Inside |
| UART transfer, printing, weight setup and label checks | Outside | Outside |

The batch test copies all 64 outputs before stopping the timer. RUN uses prepared DDR input. The [board report](../../../experiments/board_validation/P3/report.md) gives the results.
