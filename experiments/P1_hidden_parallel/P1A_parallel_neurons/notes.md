# P1A Parallel Neurons

## Results

1. **Did the neurons become parallel?** Yes. The neuron-loop `UNROLL` is listed as valid in `reports/csynth.rpt`; the hidden loop now has 64 sample iterations rather than 128 neuron jobs, and the datapath contains 14 multiplier paths.
2. **Did multiplication paths increase?** Yes, 7 → 14: 4 → 8 DSP MAC instances and 3 → 6 fabric multipliers.
3. **What does one iteration mean?** Both hidden neurons for one sample. `MLP_1ST_LAYER_2D_OUTER_LOOP` has trip count 64 and achieved II=1.
4. **Effective hidden complete-sample rate?** One sample can start each cycle after pipeline fill, versus about one complete sample per two cycles in P0.
5. **Resource cost?** Top-level +80 LUT, +257 FF, +4 DSP, -1 BRAM_18K. The `hidden_matrix` changed from a single BRAM-backed 128-entry array to two distributed 64-entry arrays.
6. **Did timing worsen?** No in HLS estimates: top estimated clock remains 6.952 ns against 10 ns; hidden-module estimate changes 6.773 → 6.343 ns. No critical-path or II violation is reported. Routed timing was not run.
7. **Next bottleneck?** The wrapper's input-copy command remains 452 cycles and determines the 454-cycle top-level maximum. This is outside P1's hidden-layer scope. Hidden and output layer calls remain sequential; DATAFLOW overlap is a later experiment.
8. **Decision?** **KEEP P1A.** C simulation and Verilog co-simulation both pass with zero testbench mismatches. The target hidden sample rate and 14 multiplier paths are achieved without explicit storage or sigmoid directives.

## Conditional variants

P1B is unnecessary: synthesis shows seven input banks and auto-inferred dual-port first-layer weight banks; the hidden loop reaches II=1 with no port-conflict warning.

P1C is unnecessary: `SIGMOID_TABLE` auto-maps to a 256 × 8 dual-port ROM in one BRAM, and the hidden loop reaches II=1.

Only the neuron-loop pragma was added. No topology, numerical representation, interface, wrapper protocol, output-layer mathematics, or target settings changed.
