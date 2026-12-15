# P3 hardware handoff

Vivado/Vitis 2024.2, Arty Z7-20, `MLP_CHUNK_SIZE=16`.

[design_1.bd](design_1.bd) preserves the final project wiring. PS7 FCLK_CLK0 drives the 100 MHz PL domain with reset from rst_ps7_100M. GP0 reaches mlp_maxi_wrapper_0 over axi_smc_ctrl at 0x40000000 (4 KiB). The input and output masters reach DDR through axi_smc_in/HP0 and axi_smc_out/HP1 respectively (512 MiB starting at zero).

## Rebuild

Install Digilent board files for `digilentinc.com:arty-z7-20:part0:1.1` and put Python 3 on PATH. From a Vivado 2024.2 command prompt outside the checkout, use a new output path.

```bat
vivado -mode batch -source C:/path/MLP_Accelerator/vivado/p3/build_p3.tcl -tclargs C:/build/p3_hw
```

[build_p3.tcl](build_p3.tcl) extracts the [integrated user IP](../../experiments/P3_chunk_sweep/chunk_16/IP%20package/vivado_user_ip.zip). Its RTL matches the [HLS release](../../experiments/P3_chunk_sweep/chunk_16/IP%20package/mlp_maxi_wrapper.zip). The component XML and XGUI Tcl differ. The BD expects `xilinx.com:user:mlp_maxi_wrapper:1.0` while HLS exports the hls library.

[p3_system.tcl](p3_system.tcl) loads a project-local copy of the original BD, validates it and exports standalone `exported_p3_system.tcl`. The build continues through synthesis, implementation, bitstream and XSA export. Inspect timing_summary.rpt before using a rebuild.

For the archived board test use the [original XSA and ELF](../../experiments/board_validation/P3/hardware/) and [ARM instructions](../../software/arm/p3/README.md).
