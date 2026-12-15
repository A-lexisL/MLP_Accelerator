# P0, P1A and P2A Reproduction

## Source directories

Each directory under `hls/snapshots/` contains the compute core, AXI-Lite wrapper, testbench, input data, weights, labels and sigmoid table for one architecture.

| Directory | Architecture |
|---|---|
| `hls/snapshots/P0/` | Baseline with sequential hidden and output layers. |
| `hls/snapshots/P1A/` | Unrolled hidden-neuron loop for two parallel hidden neurons. |
| `hls/snapshots/P2A/` | Parallel hidden neurons and a FIFO/DATAFLOW connection between layers. |

## HLS simulation, synthesis and IP export

Use Vitis HLS 2024.2 with `v++` and `vitis-run` on PATH and Python 3. Run from the repository root:

```sh
python3 hls/reproduce.py P0
python3 hls/reproduce.py P1A
python3 hls/reproduce.py P2A
```

The default sequence is C simulation, C synthesis, RTL co-simulation and IP packaging. `--stage csim`, `--stage synth` or `--stage cosim` stops after that stage. `--prepare-only` writes the configuration and prints commands without launching the tools. Use `--build-root` to select another output directory.

The top is `mlp_wrapper`, target is `xc7z020-clg400-1`, period is 10 ns and clock uncertainty is 27%. Outputs default to `../MLP_HLS_BUILD/reproduce/<variant>/`, outside the repository. The archived results under `experiments/` are retained.

## Vivado system reproduction

Use Vivado 2022.1.2 and the Digilent Arty Z7-20 board definition `digilentinc.com:arty-z7-20:part0:1.1`. Extract one archived IP package for each separate project:

```sh
python3 -m zipfile -e "experiments/P0_baseline/IP package/mlp_wrapper.zip" ../ip_repo/P0
python3 -m zipfile -e "experiments/P1_hidden_parallel/IP package/mlp_wrapper.zip" ../ip_repo/P1A
python3 -m zipfile -e "experiments/P2_hidden_output_dataflow/IP package/mlp_wrapper.zip" ../ip_repo/P2A
vivado -mode batch -source vivado/build_variant.tcl -tclargs P0
vivado -mode batch -source vivado/build_variant.tcl -tclargs P1A
vivado -mode batch -source vivado/build_variant.tcl -tclargs P2A
```

All three IPs share one VLNV, so each project uses only its selected IP directory. The script creates a missing project from `vivado/p0_system.tcl`, an exported block design from the tested P0 system. It retains the PS/DDR/UART configuration, 100 MHz PL clock, reset/AXI connections and address assignment. It does not require an existing P0 project. Existing projects are reopened without replacing their block designs.

The original project has no additional user XDC files. PS/DDR pin and clock constraints are generated from the PS configuration and board definition; each packaged HLS IP includes its OOC XDC. The build uses the retained default Vivado synthesis and implementation strategies.

Projects are written to `../vivado_runs/mlp_<variant>/`; XSA and bitstream to `../hardware/<variant>/`; new raw reports to `../reproduced_reports/<variant>/`. The archived experiment reports are not overwritten.

## ARM application and board run

For each exported XSA, prepare the files consumed by the existing board runner:

```sh
python3 software/arm/prepare_hardware.py P0
python3 software/arm/prepare_hardware.py P1A
python3 software/arm/prepare_hardware.py P2A
```

The helper extracts `ps7_init.tcl` and the included bitstream. It can also accept `--xsa` and `--output` for a supplied hardware handoff. Follow `software/arm/README.md` for standalone BSP creation, ARM compilation, UART capture and the XSCT board runner. Firmware, compiler/linker inputs and run scripts are under `software/arm/`.

