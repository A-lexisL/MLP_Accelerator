# P0 Baseline

## Architecture

AXI-Lite input/weight transfer → persistent `stored_input` / `stored_weights1` / `stored_weights2` → hidden layer → `hidden_matrix` → output layer. `MLP_RUN` executes the two layer calls in sequence; `MLP_LOAD_INPUT` and `MLP_LOAD_WEIGHTS` copy data into the persistent buffers.

## Baseline Bottlenecks

- The proposed hidden-layer II=4 bottleneck is **not present in this run**: target II=1 and achieved II=1. The flattened loop has 128 iterations, iteration latency 7, and loop latency 133 cycles.
- The hidden layer has seven multiplication paths: four DSP MAC instances plus three LUT/fabric multipliers. Its module uses 4 DSP, 233 FF, and 495 LUT.
- The stored input and first-layer weights are split into seven depth-64 and eight depth-2 single-port arrays, respectively. The reports establish the port structure, but do not show a hidden-layer II penalty from it.
- The hidden and output layers execute in sequence. A full 8-bit × 128 `hidden_matrix` is materialized as one BRAM with one read and one write port.
- The AXI-Lite control/interface instance uses 459 LUT, 474 FF, and one BRAM. This is a substantial share of the top-level 2250 LUT and 1123 FF. The largest top-level command-path latency is 454 cycles; the input-copy module is 452 cycles. These are not inference-only latency figures.
- The output-layer loop has achieved II=1 and latency 69 cycles. Its module uses one DSP MAC, one LUT/fabric multiplier, 132 FF, and 176 LUT.

Evidence: `reports/mlp_wrapper_csynth.rpt`, the two layer-specific `*_csynth.rpt` files, `reports/csynth.rpt`, and generated RTL in the local component. C simulation and RTL co-simulation both pass; see `logs/` and `reports/cosim.rpt`. HLS resource and clock figures are estimates, not implemented timing.

`v++ -c --mode hls` generated an IP archive as a side effect of synthesis. No separate implementation or export command was run.

## Next Optimization

P1 focus: increase local operand bandwidth and prepare hidden-layer parallelism.

Do not change source yet. First use the Schedule Viewer and memory report to check whether the current bank structure limits any planned parallelism; the P0 hidden loop already achieves II=1.
