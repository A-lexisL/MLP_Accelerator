# P2A Notes

1. **Was the full hidden_matrix barrier removed?** Yes. It is absent from `mlp()` and the P2A synthesis memory list. The boundary is a depth-2 16-bit FIFO.
2. **Did output start before all hidden samples finished?** Synthesis structurally permits this: `mlp` is `dataflow`, contains two independent extracted processes, and connects them with `hidden_fifo`. The direct `mlp` latency is 87 cycles, far below the ~142-cycle sum of P1's sequential stages. CoSim confirms the completed transactions and no deadlock; a per-process timing trace remains for GUI inspection.
3. **Evidence for concurrent execution:** `reports/dataflow_evidence.txt`, `reports/mlp_csynth.rpt` (Pipeline Type `dataflow`, two process instances, FIFO detail), and generated `mlp_wrapper_fifo_w16_d2_S` RTL.
4. **Hidden II:** 1; 64 sample iterations, iteration latency 8, loop latency 70, module latency 81.
5. **Output II:** 1; 64 sample iterations, iteration latency 7, loop latency 69, module latency 74.
6. **Steady-state throughput:** One sample per cycle can start in each stage after fill. This is a stage-level HLS result; CoSim PASS confirms no deadlock; dynamic FIFO occupancy still needs Dataflow Viewer inspection.
7. **Did batch latency improve?** HLS compute estimate: P1 ~142 sequential cycles (71+71), P2A dataflow 87, about 55 fewer. Top max changes only 454→453 because the LOAD_INPUT path dominates.
8. **Did first-result latency improve?** Not directly available in static reports. No per-sample first-result number is emitted in the saved reports. Inspect the Dataflow Viewer/CoSim trace if a numeric value is required.
9. **Did BRAM usage change?** No, 2→2 top. P1 hidden_matrix already used distributed storage (0 BRAM); P2A FIFO uses 0 BRAM.
10. **Did LUT/FF increase?** FIFO itself uses 99 FF and dataflow control uses some logic, but top totals decrease by 169 LUT and 80 FF. DSP increases 9→12 due to changed operator binding; total hidden multiplication paths remain 14 (10 DSP MAC + 4 fabric).
11. **Did timing pass?** HLS estimate 6.952 ns under 10 ns; 0.35 ns slack after 2.70 ns uncertainty. Routed timing not run.
12. **Is finer internal stage splitting necessary?** No based on synthesis: Hidden II=1, Output II=1, timing passes. CoSim PASS is now confirmed; no further internal splitting is justified by this experiment.

`DATAFLOW` overlaps hidden and output as tasks. `PIPELINE` schedules multiply/add/scale/sigmoid operations within each task. An 8-cycle hidden iteration latency does not prevent II=1.

Synthesis warning `HLS 200-1449`: output process also reads weights from the caller; AMD notes this may lower throughput. Measured loop II remains 1 and the dataflow module report shows overlap. CoSim passes, each RUN is 56 cycles faster, and no II violation is reported. The warning does not trigger a refinement in this experiment; inspect Dataflow Viewer only if later measurements expose stalls. CSim reports maximum software stream queue depth 64 because CSim executes the producer call before the consumer; this is not the synthesized FIFO depth, which the report confirms as 2.

The `v++ -c --mode hls` command automatically packaged a local Vivado IP archive during HLS compilation. No separate implementation or export command was requested or run. The generated archive remains only in the local build directory.

## CoSim outcome and selection

Verilog/XSIM co-simulation passed all 11 wrapper transactions, followed by a PASS from the C post-check. No deadlock was reported. The testbench checks 64 labels in each of two repeated RUNs and 64 outputs after a bias-only weight reload; mismatch count is zero at the wrapper boundary. Source producer and consumer each iterate exactly 64 times and transfer one complete pair per sample, preserving order.

The three valid RUN transactions are indices 5, 6, and 8 in `reports/result.transaction.rpt`. P1 latencies 1206, 608, 621 become P2A 1150, 552, 565: **56 cycles lower for every RUN**. Total test cycles fall 5325→5157, exactly 3×56 fewer. This is stronger practical evidence of batch overlap than the approximate additive P1 synthesis estimate. It does not measure first-result latency separately.

**KEEP P2A; P2 DONE.** Dataflow is recognized, hidden/output II=1, HLS 10 ns timing passes, and functional CoSim passes. Do not enter II/timing refinement or split the internal stages further. The next system-level latency constraint is the unchanged wrapper LOAD_INPUT copy path (452-cycle HLS module), outside P2 scope.
