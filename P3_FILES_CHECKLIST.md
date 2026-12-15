# P3 Files Needed for Final Submission

## ARM benchmark and serial demonstration

- [ ] The final tested ARM C sources, including all application headers and the generated accelerator driver/register definitions.
- [ ] Identify which application produced the timing record and which handled the UART demonstration; include both if they differ.
- [ ] The PC program that sends the input CSV over UART and captures the returned predictions, with its Python dependencies and usage.
- [ ] Application build settings: compiler/tool version, optimization flags, linker script, BSP/platform creation steps, CPU/timer frequencies and cache policy.
- [ ] Keep the actual timer start/end locations in the source. State whether batch timing includes DDR buffer copies, input flush, output invalidation and result reads. Keep printing and label checks outside the timed regions.

The final report uses 1,000 trials with total RUN ticks `2681351` and total batch ticks `3381028` at `325000000` Hz. Preserve the matching UART text in the existing P3 report or one capture file, with the warmup and label-check result.

## Hardware integration and handoff

- [ ] A block-design Tcl or complete editable design sources, together with any user constraints. Preserve the PS configuration, PL clock/reset, AXI-Lite control, DDR/HP connections and address assignment.
- [ ] The scripts/steps used for synthesis, implementation, bitstream generation and XSA export.
- [ ] The final P3 IP ZIP, or a source/configuration/export flow that regenerates it. The imported IP must match the design used for the board measurements.
- [ ] A tested XSA including bitstream and PS initialization, or a complete route to regenerate that handoff. A ready-to-run ELF is useful alongside the required application sources.

## HLS build correspondence

- [ ] Record the source revision and `MLP_CHUNK_SIZE` used for the board IP. The retained Vivado timing paths contain the 16-sample specialization; the current generic source defaults to chunk 8 unless overridden.
- [ ] Provide the chunk-sweep runner referenced by `experiments/P3_chunk_sweep/README.md`, or equivalent simulation/synthesis/co-simulation commands.
- [ ] Make HLS configuration paths portable; the retained configurations currently contain one Windows checkout's absolute paths.

Existing HLS core/wrapper sources, testbench/data, chunk reports and Vivado reports need not be duplicated. Full build caches, waveform databases and raw CSim console logs are not requested by this checklist.
