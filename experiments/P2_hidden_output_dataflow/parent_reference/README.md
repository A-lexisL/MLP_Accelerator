# Selected P1 parent

- Selected P1: **P1A parallel neurons**, as recorded in [P1 README](../../P1_hidden_parallel/README.md).
- Git HEAD at P2 start: `3d3436a feat: hls project adds and verifies new wrapper interface` on branch `hls-optimization`. The P1 source and other files were already uncommitted; this commit alone does not identify the P1 source state.
- Vitis HLS: 2024.2; Vivado IP flow.
- FPGA: `xc7z020-clg400-1`; target clock: 10 ns; top: `mlp_wrapper`.
- P1 source state: `HEAD:compute/mlp.cpp` plus one hidden-neuron `#pragma HLS UNROLL`, as documented by the P1A experiment. Reconstructed normalized-LF SHA-256: `1f53490dfc35bd71b4e49a28e00d7f59fb4ca3f0ce2b6054e4b490593b2cd2f9`.
- P2A source normalized-LF SHA-256: `a667fe7189c569388f747855d5eac0838e74588eee5bfd67ef99edb693194015`.
- [P1A metrics](../../P1_hidden_parallel/P1A_parallel_neurons/metrics.md), [notes](../../P1_hidden_parallel/P1A_parallel_neurons/notes.md), [reports](../../P1_hidden_parallel/P1A_parallel_neurons/reports/), [cosim report](../../P1_hidden_parallel/P1A_parallel_neurons/reports/cosim.rpt). These references avoid copying the full build.

P1A: hidden trip count 64, II 1, iteration latency 7, loop latency 69, module latency 71, 14 multiplication paths (8 DSP MAC, 6 fabric). Output trip count 64, II 1, iteration latency 7, loop latency 69, module latency 71. Top: estimated clock 6.952 ns, slack 0.35 ns, LUT 2330, FF 1380, DSP 9, BRAM 2. `hidden_matrix` is two 64×8 single-port distributed banks, zero BRAM. CSim and Verilog CoSim PASS with zero mismatches.
