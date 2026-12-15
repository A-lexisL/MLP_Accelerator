// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2024.2 (64-bit)
// Tool Version Limit: 2024.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2024 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
// control
// 0x00 : Control signals
//        bit 0  - ap_start (Read/Write/COH)
//        bit 1  - ap_done (Read/COR)
//        bit 2  - ap_idle (Read)
//        bit 3  - ap_ready (Read/COR)
//        bit 7  - auto_restart (Read/Write)
//        bit 9  - interrupt (Read)
//        others - reserved
// 0x04 : Global Interrupt Enable Register
//        bit 0  - Global Interrupt Enable (Read/Write)
//        others - reserved
// 0x08 : IP Interrupt Enable Register (Read/Write)
//        bit 0 - enable ap_done interrupt (Read/Write)
//        bit 1 - enable ap_ready interrupt (Read/Write)
//        others - reserved
// 0x0c : IP Interrupt Status Register (Read/TOW)
//        bit 0 - ap_done (Read/TOW)
//        bit 1 - ap_ready (Read/TOW)
//        others - reserved
// 0x10 : Data signal of ap_return
//        bit 31~0 - ap_return[31:0] (Read)
// 0x18 : Data signal of command
//        bit 31~0 - command[31:0] (Read/Write)
// 0x1c : reserved
// 0x20 : Data signal of input_ddr
//        bit 31~0 - input_ddr[31:0] (Read/Write)
// 0x24 : Data signal of input_ddr
//        bit 31~0 - input_ddr[63:32] (Read/Write)
// 0x28 : reserved
// 0x2c : Data signal of output_ddr
//        bit 31~0 - output_ddr[31:0] (Read/Write)
// 0x30 : Data signal of output_ddr
//        bit 31~0 - output_ddr[63:32] (Read/Write)
// 0x34 : reserved
// 0x38 : Data signal of sample_count
//        bit 31~0 - sample_count[31:0] (Read/Write)
// 0x3c : reserved
// 0x40 ~
// 0x4f : Memory 'weight_matrix1' (16 * 8b)
//        Word n : bit [ 7: 0] - weight_matrix1[4n]
//                 bit [15: 8] - weight_matrix1[4n+1]
//                 bit [23:16] - weight_matrix1[4n+2]
//                 bit [31:24] - weight_matrix1[4n+3]
// 0x50 ~
// 0x57 : Memory 'weight_matrix2' (3 * 8b)
//        Word n : bit [ 7: 0] - weight_matrix2[4n]
//                 bit [15: 8] - weight_matrix2[4n+1]
//                 bit [23:16] - weight_matrix2[4n+2]
//                 bit [31:24] - weight_matrix2[4n+3]
// (SC = Self Clear, COR = Clear on Read, TOW = Toggle on Write, COH = Clear on Handshake)

#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_AP_CTRL             0x00
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_GIE                 0x04
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_IER                 0x08
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_ISR                 0x0c
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_AP_RETURN           0x10
#define XMLP_MAXI_WRAPPER_CONTROL_BITS_AP_RETURN           32
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_COMMAND_DATA        0x18
#define XMLP_MAXI_WRAPPER_CONTROL_BITS_COMMAND_DATA        32
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_INPUT_DDR_DATA      0x20
#define XMLP_MAXI_WRAPPER_CONTROL_BITS_INPUT_DDR_DATA      64
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_OUTPUT_DDR_DATA     0x2c
#define XMLP_MAXI_WRAPPER_CONTROL_BITS_OUTPUT_DDR_DATA     64
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_SAMPLE_COUNT_DATA   0x38
#define XMLP_MAXI_WRAPPER_CONTROL_BITS_SAMPLE_COUNT_DATA   32
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE 0x40
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_HIGH 0x4f
#define XMLP_MAXI_WRAPPER_CONTROL_WIDTH_WEIGHT_MATRIX1     8
#define XMLP_MAXI_WRAPPER_CONTROL_DEPTH_WEIGHT_MATRIX1     16
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE 0x50
#define XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_HIGH 0x57
#define XMLP_MAXI_WRAPPER_CONTROL_WIDTH_WEIGHT_MATRIX2     8
#define XMLP_MAXI_WRAPPER_CONTROL_DEPTH_WEIGHT_MATRIX2     3

