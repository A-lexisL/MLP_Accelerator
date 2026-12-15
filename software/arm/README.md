# ARM benchmark

One bare-metal Cortex-A9 application controls the P0, P1A and P2A AXI-Lite IPs. All three packages have identical register maps. The application uses the packaged register definitions with the standalone BSP's MMIO and global-timer APIs; it does not depend on generated HLS driver initialization tables.

Prepared ELF files are stored outside the repository in `final_project/software_builds/P0/`, `P1A/` and `P2A/`. Each build uses the same P0 standalone BSP; per-variant XSA checks verify matching PS initialization and register definitions. The variant symbol changes the UART label, while the control and measurement code remains common. Pair each ELF with its matching variant's bitstream under `final_project/hardware/`.

## Application setup

After exporting an XSA with bitstream, `python3 software/arm/prepare_hardware.py P0` extracts the PS initialization and bitstream needed by `run_board.tcl`; replace P0 with P1A or P2A as appropriate. Run this command from the repository root. See `REPRODUCING.md` for the complete hardware build flow.

The command-line build below prepares the ELF without creating an Eclipse application. The following IDE steps are an alternative setup method.

1. Export the implemented Vivado hardware as an XSA including the bitstream. Create a Vitis 2022 standalone platform for `ps7_cortexa9_0` and an Empty Application.
2. Add `main.c` and `mlp_device.c` as linked source files. Add the repository's `software/arm/` and `tests/` directories to the compiler include paths for the driver header and data initializers. No C++ HLS source is needed in this application.
3. Check the accelerator address in the platform's `xparameters.h`. The application recognizes the usual `XPAR_MLP_WRAPPER_0_S_AXI_CONTROL_BASEADDR` name. For another instance name, define `MLP_BASE_ADDRESS` with the corresponding BSP address macro.
4. Build with optimization `-O2` for all variants. Define `MLP_VARIANT` as the string `"P0"`, `"P1A"`, or `"P2A"`. The default is `"P0"`; `MLP_REPETITIONS` defaults to 1000.
5. Program the matching bitstream, initialize the PS with the exported platform, and run the application. Record the UART output in the shared `experiments/board_validation/arm_performance.md` report.

The source includes the supplied input and labels. Hidden weights are transposed once from the CSV orientation to neuron-major order. Four 8-bit entries are packed into each 32-bit MMIO access, including a zero-padded final output-weight word.

## Command-line build

`create_platform.tcl` creates the standalone platform and BSP from an XSA using XSCT 2022.1. It does not create an Eclipse application project:

```text
xsct create_platform.tcl P0 /path/to/mlp_p0.xsa /path/to/vitis_workspace
```

Build and link the application against the exported BSP without starting the IDE:

```text
python3 build.py --variant P0 --bsp /path/to/vitis_workspace/mlp_p0_platform/export/mlp_p0_platform/sw/mlp_p0_platform/standalone_domain --output /path/to/software_builds/P0 --compiler /path/to/arm-none-eabi-gcc
```

The build produces an ELF, a linker map and a manifest with compiler flags and input hashes. `lscript.ld` is the generated Arty Z7-20 Cortex-A9 linker script; code resides in the board's 512 MB DDR region. `standalone.spec` uses BSP startup code instead of the toolchain's default CRT startup. Replace the linker script when targeting a different memory layout.

## Board execution

`test_board.py` captures UART at 115200 baud and invokes `run_board.tcl` through XSCT in the selected container. The Tcl script resets the single attached Cortex-A9 target, programs the matching bitstream, initializes the PS/DDR and downloads the matching ELF. It checks the return from `main` before BSP cleanup. UART label and timing checks must pass before proceeding to the next variant.

The runner updates only `experiments/board_validation/arm_performance.md`, including timing tables and captured UART output. Debug logs stay in a temporary directory outside the repository. Use `--replace` for a deliberate rerun of existing measurements. An invocation uses the UART channel's stable `/dev/serial/by-id/` path and the XSCT executable path inside the container:

```text
python3 test_board.py --serial /dev/serial/by-id/<board-uart-interface> --xsct /path/to/Vitis/2022.1/bin/xsct
```

Use `--variants P0` to run a single case. JTAG reset and programming affect the connected board; connect only the intended target before running the script.

## Measurement

Weights are loaded once and timed separately. Five warmup batches precede the measurements. Each of the following tests runs 1000 times and checks all 64 labels after every batch:

- `run_ps_observed`: command submission, completion polling and status read with weights and input already committed. Output reads and label checks are outside this interval.
- `batch_input_to_output`: input-window writes, LOAD_INPUT, RUN and output-window reads. Label checks and UART printing are outside this interval. Weight setup, PC communication and board programming are excluded.

Times use the Cortex-A9 global timer and `COUNTS_PER_SECOND` from the actual BSP. Timer ticks are not PL clock cycles. The CSV output includes raw total/min/max ticks and approximate mean nanoseconds. RUN timing includes PS/MMIO overhead and is not a direct hardware cycle count. No timer-overhead subtraction is applied.

Use the same CPU/PL clocks, BSP, compiler flags, cache settings, interconnect and repetition count for all three variants. Maintain a 100 MHz PL clock for the planned comparison only if implementation meets timing. A command timeout aborts the application; reset the accelerator before retrying.

## P3 DDR benchmark

See the [P3 ARM application and UART sender](p3/README.md) for the separate Vitis 2024.2 workflow.
