# SOFT: ARM CPU inference

This package runs the 7-input, 2-hidden-neuron, 1-output MLP on one ARM Cortex-A9 core. The PC sends inputs over UART; ARM receives a batch, computes the outputs, and returns predictions and timer ticks. No MLP accelerator IP is used.

## Results

Measured on Arty Z7-20 on December 5, 2026, using a 650 MHz CPU, `-O0`, and enabled instruction/data caches.

| Metric | Result |
| --- | --- |
| Compute time for 64 samples | 53.671 us |
| Average compute time per sample | 0.839 us, batch time divided by 64 |
| Encoded outputs matching Python | 64/64 |
| Labels matching ground truth | 64/64, 100% |
| Full PC-to-board exchange | 1139.416 ms |
| Software image sections | 81731 bytes: text 56183, data 1792, bss 23756 |
| Existing platform PL utilization | 3105 LUTs, 2676 FFs, 14 DSPs, 0 BRAM tiles |

Compute timing covers only `mlp_soft_batch`, excluding UART, parsing, acknowledgments, and printing. The exchange uses 115200 baud, 8N1, ASCII CSV and one acknowledgment per row.

One run is sufficient to demonstrate functionality. These timing numbers are single-run observations, without explicit warmup or repeated statistics; repeated runs are needed to assess timing stability. The per-sample average is not an isolated single-sample latency.

Software section sizes include runtime libraries and reserved space, not just the MLP or its peak memory use. PL utilization includes the old Lab ALUs and infrastructure, not an MLP accelerator. Compare SOFT and hardware implementations using identical inputs, precision, batch sizes and timing boundaries; report software bytes separately from FPGA resources.

## Package contents

| Path | Purpose |
| --- | --- |
| `src/main.c` | UART reception, batching, timing and responses |
| `src/mlp_soft.c`, `mlp_soft.h` | CPU inference |
| `src/uart_protocol.c`, `uart_protocol.h` | Strict command and sample parsing |
| `src/soft_model.h` | Firmware weights and sigmoid table; no built-in inputs or labels |
| `src/serial_client.py` | Send CSV inputs, validate results and save output files |
| `src/mlp_inference.py` | Python numerical reference |
| `src/data`, `src/tests`, `src/vitis` | Test data, optional checks, and build/launch settings |
| `src/rebuild.py` | Recreate the platform, FSBL and application from the supplied XSA |
| `platform/platform_export.zip` | Complete platform export: XPFM, XSA, bitstream, PS initialization, FSBL, BSP, headers and libraries |
| `platform/mlp_soft_tested.elf` | Application used for the original board experiment |
| `platform/package_manifest.json` | Package checksums and rebuild validation |

The archive extracts to `lab2_section5_platform`. Its XPFM is at the top level; hardware files are under `hw`, FSBL under `sw/boot`, and the standalone BSP under `sw/standalone_ps7_cortexa9_0`. This is a complete hardware handoff and software platform, not an editable Vivado source project. Reproducing this experiment does not require the original Lab workspace or regenerating the bitstream.

## Reproduce

Requirements: Windows, Vitis 2026.1 with Zynq-7000 support and USB JTAG drivers, Python, Arty Z7-20 and a USB data cable. Use JTAG boot mode; PYNQ and an SD card image are not required.

From the repository root, adjust the Vitis installation path and choose a short, unused workspace path:

```powershell
$env:SOFT_WORKSPACE = "E:\soft_ws1"
& "D:\AMD\2026.1\Vitis\bin\vitis.bat" -s .\SOFT\src\rebuild.py
```

The script extracts the supplied platform and rebuilds the platform, FSBL and six firmware source files from XSA. It refuses to overwrite an existing application. Windows build paths must be short; without the environment variable, the default is `SOFT/outputs/ws`.

Open the generated workspace in Vitis. Connect and power the board, select `mlp_soft`, and Run. The generated launch configuration uses FSBL initialization and exit function `FsblHandoffJtagExit`. Close any Vitis terminal occupying COM4, keeping the USB connected, then run:

```powershell
python -m pip install -r .\SOFT\src\requirements.txt
python .\SOFT\src\serial_client.py --port COM4
```

Adjust `--port` if necessary. The client reads `src/data` by default and writes `result_fromUART.csv`, `labels_fromUART.csv`, `timings.csv`, `summary.json` and `transcript.txt` to `SOFT/outputs/uart`. The two result CSVs have one value per line, without headers. Reconnect and Run the firmware after power loss; otherwise the client can send another batch without a download.

Use `--batch-size 17` for smaller batches. Files longer than 64 samples are split automatically. To replay the 70-sample test without ground truth labels:

```powershell
python .\SOFT\src\serial_client.py --port COM4 --x .\SOFT\report\evidence\custom70\X_custom70.csv --skip-labels --batch-size 17 --output-dir .\SOFT\outputs\custom70
```

Inputs are headerless rows of seven integers in 0..255, retaining the unsigned /256 encoding. Each layer accumulates in 32 bits and shifts right by eight bits once. Hidden LUT indices saturate at 255; the output layer is linear and classification uses output >=128. Updating model CSVs also requires updating `soft_model.h` and rebuilding the firmware.

Alternatively, extract the platform archive and add its XPFM on Vitis's application platform selection page. Create an empty application for `standalone_ps7_cortexa9_0`, copy the six C/header firmware files into application `src`, and use the supplied `src/vitis` compiler/linker settings. Select the extracted bitstream and `sw/boot/fsbl.elf` in the Run configuration. The supplied tested application ELF can also be selected directly for a diagnostic run.

Platform, FSBL and application were rebuilt in a fresh workspace on December 7; image section sizes matched the original build. That rebuild was not retested on the board. Timing above remains from December 5.

## What the reports mean

All raw records are under `report/evidence`. They are different views of a few tests, not many independent benchmark runs.

| Evidence | Read it for |
| --- | --- |
| `standard64/summary.json`, `timings.csv` | Main correctness counts and timing |
| `standard64/*fromUART.csv` | Per-sample board outputs and labels |
| `standard64/transcript.txt` | Commands and responses from the same run |
| `custom70` | Reordered inputs, boundary patterns and a partial final batch; 70/70 match Python, not ground-truth accuracy |
| `error_recovery` | Invalid input rejection and interrupted-transfer recovery |
| `app_build.log`, `platform_utilization.rpt` | Original compiler flags, software sections and existing platform resources |
| `successful_launch.txt`, `clean_rebuild.log` | Board download and fresh-workspace build evidence |
| `environment.json`, `manifest.json` | Original experiment configuration and source fingerprints |

Generated rerun outputs are ignored by Git. Original evidence remains unchanged.
