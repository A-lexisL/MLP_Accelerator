# Reproduction

Run the commands below from the repository root unless a different directory is stated. Use Python 3 and the tool version listed for each stage. The FPGA is `xc7z020-clg400-1` on the Digilent Arty Z7-20.

## Source directories

| Implementation | Sources | Top / application |
|---|---|---|
| P0 | `hls/snapshots/P0/` | `mlp_wrapper` |
| P1A | `hls/snapshots/P1A/` | `mlp_wrapper` |
| P2A | `hls/snapshots/P2A/` | `mlp_wrapper` |
| P3 | `compute/`, `wrapper/mlp_maxi_wrapper.*`, `tests/` | `mlp_maxi_wrapper` |
| ARM P0/P1A/P2A | `software/arm/` | Shared AXI-Lite benchmark |
| ARM P3 | `software/arm/p3/` | UART input, DDR inference and benchmark |
| SOFT | `SOFT/src/` | Cortex-A9 inference and PC UART client |

Each HLS snapshot includes its compute core, wrapper, testbench and data. P3 uses the shared root sources. The board configuration is `MLP_CHUNK_SIZE=16`.

## HLS simulation, synthesis and IP export

Use Vitis HLS 2024.2 with `v++` and `vitis-run` on PATH:

```sh
python3 hls/reproduce.py P0
python3 hls/reproduce.py P1A
python3 hls/reproduce.py P2A
python3 hls/run_p3_chunk_sweep.py --out ../MLP_HLS_BUILD/p3_release --sizes 16 --package
```

Each command runs C simulation, synthesis, Verilog co-simulation and IP packaging. P0/P1A/P2A outputs default to `../MLP_HLS_BUILD/reproduce/<variant>/`. P3 outputs are under the supplied `--out` directory. All use a 10 ns target and 27% clock uncertainty.

For P0/P1A/P2A, `--stage csim`, `--stage synth` or `--stage cosim` stops after the selected stage; `--prepare-only` writes the configuration and prints commands without running HLS. Use `--build-root` to change the output directory.

To reproduce the five P3 chunk-size cases:

```sh
python3 hls/run_p3_chunk_sweep.py --out ../MLP_HLS_BUILD/p3_sweep
```

This runs sizes 4, 8, 16, 32 and 64 through co-simulation. `--config-only` generates configurations without launching HLS. Each invocation needs new case directories. See the [chunk-sweep results](experiments/P3_chunk_sweep/README.md).

## P0/P1A/P2A Vivado systems

Use Vivado 2022.1.2 and the Digilent board definition `digilentinc.com:arty-z7-20:part0:1.1`. Extract the supplied IP ZIPs and build one project per variant:

```sh
python3 -m zipfile -e "experiments/P0_baseline/IP package/mlp_wrapper.zip" ../ip_repo/P0
python3 -m zipfile -e "experiments/P1_hidden_parallel/IP package/mlp_wrapper.zip" ../ip_repo/P1A
python3 -m zipfile -e "experiments/P2_hidden_output_dataflow/IP package/mlp_wrapper.zip" ../ip_repo/P2A
vivado -mode batch -source vivado/build_variant.tcl -tclargs P0
vivado -mode batch -source vivado/build_variant.tcl -tclargs P1A
vivado -mode batch -source vivado/build_variant.tcl -tclargs P2A
```

All three IPs share one VLNV, so each project uses only its selected IP directory. `vivado/p0_system.tcl` creates the PS/DDR/UART configuration, 100 MHz PL clock, reset/AXI connections and control address `0x40000000`. Existing projects are reopened without replacing their block designs.

The design has no additional user XDC files. PS/DDR pin and clock constraints come from the PS configuration and board definition; each packaged HLS IP supplies its OOC XDC. The scripts use the recorded default Vivado synthesis and implementation strategies.

Projects go to `../vivado_runs/mlp_<variant>/`, XSA and bitstream to `../hardware/<variant>/`, and new raw reports to `../reproduced_reports/<variant>/`.

## P3 Vivado system

Use Vivado 2024.2, the same Digilent board definition and Python on PATH. Choose a new output directory:

```sh
vivado -mode batch -source vivado/p3/build_p3.tcl -tclargs ../vivado_runs/mlp_p3
```

The script extracts the supplied Vivado user IP, restores `vivado/p3/design_1.bd`, validates it, and runs synthesis, implementation, bitstream generation and XSA export. The control interface uses GP0; the input and output masters reach DDR through HP0 and HP1. Outputs include `MLP_PingPong_ArtyZ7.xsa` and `timing_summary.rpt`. See [P3 hardware](vivado/p3/README.md).

For the recorded board configuration, the supplied XSA and ELF are in `experiments/board_validation/P3/hardware/`.

## ARM applications and board runs

For P0/P1A/P2A, extract the hardware initialization files from each exported XSA:

```sh
python3 software/arm/prepare_hardware.py P0
python3 software/arm/prepare_hardware.py P1A
python3 software/arm/prepare_hardware.py P2A
```

Follow [ARM benchmark](software/arm/README.md) for XSCT platform/BSP creation, `-O2` application builds and JTAG/UART execution. The helper supports `--xsa` and `--output` for another hardware handoff. The P0/P1A/P2A benchmark embeds the supplied inputs and labels.

For P3, follow [ARM and UART](software/arm/p3/README.md): create a standalone Cortex-A9 platform from the supplied or rebuilt XSA, stage the application with `software/arm/p3/build.py`, then build and run it in Vitis 2024.2. The PC sender reads `X_serial.txt` and transmits the 64-sample dataset over UART. The application returns predictions and benchmark rows. A tested ELF is supplied with the XSA.

For the ARM-only baseline, follow [SOFT reproduction](SOFT/README.md#reproduce) using Vitis 2026.1. It includes platform rebuilding, firmware launch, the PC sender and the standard64/custom70 checks.

## Results

Original HLS results and IP packages are under `experiments/P0_baseline/`, `P1_hidden_parallel/`, `P2_hidden_output_dataflow/` and `P3_chunk_sweep/`. Raw Vivado reports and board timings are under `experiments/board_validation/`. SOFT results are under `SOFT/report/`. Keep new measurements separate from these recorded results.
