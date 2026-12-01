# MLP_Accelerator
## Directory layout

- `compute/`: MLP compute core and its public header.
- `wrapper/`: Single-buffer AXI-Lite wrapper and command/status interface.
- `tests/`: Compute-core and wrapper testbenches, CSV data and `.inc` initializers. The compute core also uses the sigmoid table in this directory.
- `software/`: Python reference implementation; its default input directory is `tests/`.

## Solution1(Baseline)
### Compute
For the first layer, HLS automatically unrolls the seven-feature dot product and flattens the sample/neuron loops into 128 pipelined iterations. The second layer is similar. Two layers run sequentially. 

### Single-buffer wrapper
`mlp_wrapper` is the AXI-Lite top-level function. It calls the existing `mlp` compute core and stores one committed input batch and one weight set in static internal buffers. The argument arrays are transfer windows; each load command copies the selected data into its owned buffer. Weights and inputs remain available until reloaded or reset.

| Command | Value | Operation |
| --- | --- | --- |
| `MLP_GET_STATUS` | 0 | Return the current readiness flags. |
| `MLP_LOAD_WEIGHTS` | 1 | Commit the `2x8` and `1x3` weight matrices; invalidate old results. |
| `MLP_LOAD_INPUT` | 2 | Commit the `64x7` input matrix; invalidate old results. |
| `MLP_RUN` | 3 | Infer from committed data and write 64 labels. Both readiness flags must be set. |

The return value is a bitmask: weights ready `0x01`, input ready `0x02`, output valid `0x04`, configuration missing `0x08`, and invalid command `0x10`. Error bits describe the current command. Hardware reset clears the three validity flags. Busy and command completion use the generated `ap_idle` and `ap_done` controls.

ARM submits one command at a time with auto-restart disabled. Write the transfer windows, set the command and start the IP, wait for completion, then read the returned status. Read valid results before reloading data or starting another inference. The same committed batch can be run again without another load.

In the Vitis HLS GUI, set Design Files to `compute/mlp.cpp` and `wrapper/mlp_wrapper.cpp`, select `mlp_wrapper` as top, and use the Vivado IP flow. Select only `tests/test_mlp_wrapper.cpp` as the C/C++ testbench. For compute-core verification, select `mlp` as top and `tests/test_mlp.cpp` as the testbench. Solutions in the same project share the file list. 
