# P3 m_axi ping-pong chunk-size sweep

Compare `MLP_CHUNK_SIZE=4`, `8`, `16`, `32`, and `64` with the same source, top (`mlp_maxi_wrapper`), FPGA (`xc7z020-clg400-1`), and 10 ns clock in Vitis HLS 2024.2. Chunk 64 is the single-chunk control: it cannot overlap loading the next chunk with computing the current chunk.

From the repository root in a Vitis 2024.2 command prompt use the [portable runner](../../hls/run_p3_chunk_sweep.py) with fresh directories outside Git.

```bat
python hls/run_p3_chunk_sweep.py --out C:/build/sweep
python hls/run_p3_chunk_sweep.py --out C:/build/release --sizes 16 --package
```

Each case runs CSim, synthesis and Verilog CoSim in sequence, stopping on failure. Reports and logs stay in the external case folder. Use `--config-only` to inspect generated configurations. Historical hls_config.cfg files contain archival machine paths. The runner resolves this checkout and sets both design and testbench chunk flags explicitly.

The [chunk-16 HLS ZIP](chunk_16/IP%20package/mlp_maxi_wrapper.zip) and [Vivado user IP](chunk_16/IP%20package/vivado_user_ip.zip) contain matching RTL. Use the latter for the [tested block design](../../vivado/p3/README.md).

## Results (Vitis HLS 2024.2)

All five chunk variants passed CSim, C Synthesis, and Verilog CoSim. The testbench reported zero mismatches for 64, 19, 8, and 1 samples. Each variant retained one compute instance with 12 DSP, and hidden and output loops both achieved II=1. P2A also passed CSim and Verilog CoSim with zero mismatches; it uses a different AXI-Lite wrapper protocol.

The 64-sample RUN is transaction 3 in each chunk variant's `reports/result.transaction.rpt`. P2A's valid RUNs are transactions 5, 6, and 8 in its own testbench. Its separate `LOAD_INPUT` is transaction 4 (925 cycles), while the m_axi variants assume the input is already prepared in PS DDR. The complete CoSim report for each design covers 11 different testbench transactions; aggregate cycle counts across P2A and m_axi are not directly comparable.

| Design | I/O architecture | 64-sample valid RUN cycles | CoSim total cycles (11 transactions) | LUT | FF | DSP | BRAM_18K | Estimated clock |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| P2A | AXI-Lite input/output; persistent local input | 1150 first; 552 repeated | 5157 | 2161 | 1300 | 12 | 2 | 6.952 ns |
| Chunk 4 | DDR m_axi input/output; ping-pong | 914 | 2224 | 6273 | 3426 | 12 | 4 | 7.300 ns |
| Chunk 8 | DDR m_axi input/output; ping-pong | 732 | 1958 | 6296 | 3445 | 12 | 4 | 7.300 ns |
| Chunk 16 | DDR m_axi input/output; ping-pong | **669** | 1895 | 6324 | 3464 | 12 | 4 | 7.300 ns |
| Chunk 32 | DDR m_axi input/output; ping-pong | **669** | **1853** | 6370 | 3483 | 12 | 4 | 7.300 ns |
| Chunk 64 | DDR m_axi input/output; one chunk | 718 | 1902 | 6419 | 3502 | 12 | 4 | 7.300 ns |

Chunk 32 passed CSim, synthesis, and Verilog CoSim with zero mismatches. Its 64-sample RUN ties chunk 16 at 669 cycles. Its 11-transaction test completes 42 cycles sooner because its two 19-sample RUNs each take 21 fewer cycles (280 and 310 versus 301 and 331). Chunk 32 costs 46 more LUT and 19 more FF than chunk 16.

P2A's `mlp` compute module is estimated at 87 cycles after the input has been loaded; this is not a wrapper transaction latency. The P2A CoSim test also has a third valid RUN of 565 cycles after reloading weights. None of these numbers includes PS software preparation, cache maintenance, or board-level interconnect effects.

Chunks 16 and 32 tie for the fastest 64-sample RUN among the five m_axi cases. Chunk 16 is the smaller choice for fixed 64-sample batches; chunk 32 is faster for the particular mix of smaller batches in this testbench. Chunk 16 is 63 cycles faster than chunk 8 (8.6%) and 49 cycles faster than the one-chunk control (6.8%) for the 64-sample RUN. This is an RTL CoSim comparison, not a board-level end-to-end measurement. The 10 ns target and 2.70 ns clock uncertainty leave no margin against the 7.300 ns HLS estimated clock; see the [P3 routed timing](../board_validation/P3/report.md) for the integrated chunk-16 design. P2A's 6.952 ns HLS estimate leaves about 0.348 ns of margin under the same budget.

The input and output m_axi ports inferred variable-length bursts but remain 8 bits wide in all variants. Changing chunk size did not change datapath II or m_axi width. Larger chunks reduce the number of chunk launches (16, 8, 4, 2, and 1 launches for sizes 4, 8, 16, 32, and 64 respectively), while each load takes longer. The 64-sample RUN measurements favor sizes 16 and 32 equally; resource use favors 16.
