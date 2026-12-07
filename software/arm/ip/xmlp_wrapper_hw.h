// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2024.2 (64-bit)
// Tool Version Limit: 2024.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2024 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
// control
// 0x000 : Control signals
//         bit 0  - ap_start (Read/Write/COH)
//         bit 1  - ap_done (Read/COR)
//         bit 2  - ap_idle (Read)
//         bit 3  - ap_ready (Read/COR)
//         bit 7  - auto_restart (Read/Write)
//         bit 9  - interrupt (Read)
//         others - reserved
// 0x004 : Global Interrupt Enable Register
//         bit 0  - Global Interrupt Enable (Read/Write)
//         others - reserved
// 0x008 : IP Interrupt Enable Register (Read/Write)
//         bit 0 - enable ap_done interrupt (Read/Write)
//         bit 1 - enable ap_ready interrupt (Read/Write)
//         others - reserved
// 0x00c : IP Interrupt Status Register (Read/TOW)
//         bit 0 - ap_done (Read/TOW)
//         bit 1 - ap_ready (Read/TOW)
//         others - reserved
// 0x010 : Data signal of ap_return
//         bit 31~0 - ap_return[31:0] (Read)
// 0x018 : Data signal of command
//         bit 31~0 - command[31:0] (Read/Write)
// 0x01c : reserved
// 0x020 ~
// 0x02f : Memory 'weight_matrix1' (16 * 8b)
//         Word n : bit [ 7: 0] - weight_matrix1[4n]
//                  bit [15: 8] - weight_matrix1[4n+1]
//                  bit [23:16] - weight_matrix1[4n+2]
//                  bit [31:24] - weight_matrix1[4n+3]
// 0x030 ~
// 0x037 : Memory 'weight_matrix2' (3 * 8b)
//         Word n : bit [ 7: 0] - weight_matrix2[4n]
//                  bit [15: 8] - weight_matrix2[4n+1]
//                  bit [23:16] - weight_matrix2[4n+2]
//                  bit [31:24] - weight_matrix2[4n+3]
// 0x040 ~
// 0x07f : Memory 'output_matrix' (64 * 8b)
//         Word n : bit [ 7: 0] - output_matrix[4n]
//                  bit [15: 8] - output_matrix[4n+1]
//                  bit [23:16] - output_matrix[4n+2]
//                  bit [31:24] - output_matrix[4n+3]
// 0x200 ~
// 0x3ff : Memory 'input_matrix' (448 * 8b)
//         Word n : bit [ 7: 0] - input_matrix[4n]
//                  bit [15: 8] - input_matrix[4n+1]
//                  bit [23:16] - input_matrix[4n+2]
//                  bit [31:24] - input_matrix[4n+3]
// (SC = Self Clear, COR = Clear on Read, TOW = Toggle on Write, COH = Clear on Handshake)

#define XMLP_WRAPPER_CONTROL_ADDR_AP_CTRL             0x000
#define XMLP_WRAPPER_CONTROL_ADDR_GIE                 0x004
#define XMLP_WRAPPER_CONTROL_ADDR_IER                 0x008
#define XMLP_WRAPPER_CONTROL_ADDR_ISR                 0x00c
#define XMLP_WRAPPER_CONTROL_ADDR_AP_RETURN           0x010
#define XMLP_WRAPPER_CONTROL_BITS_AP_RETURN           32
#define XMLP_WRAPPER_CONTROL_ADDR_COMMAND_DATA        0x018
#define XMLP_WRAPPER_CONTROL_BITS_COMMAND_DATA        32
#define XMLP_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE 0x020
#define XMLP_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_HIGH 0x02f
#define XMLP_WRAPPER_CONTROL_WIDTH_WEIGHT_MATRIX1     8
#define XMLP_WRAPPER_CONTROL_DEPTH_WEIGHT_MATRIX1     16
#define XMLP_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE 0x030
#define XMLP_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_HIGH 0x037
#define XMLP_WRAPPER_CONTROL_WIDTH_WEIGHT_MATRIX2     8
#define XMLP_WRAPPER_CONTROL_DEPTH_WEIGHT_MATRIX2     3
#define XMLP_WRAPPER_CONTROL_ADDR_OUTPUT_MATRIX_BASE  0x040
#define XMLP_WRAPPER_CONTROL_ADDR_OUTPUT_MATRIX_HIGH  0x07f
#define XMLP_WRAPPER_CONTROL_WIDTH_OUTPUT_MATRIX      8
#define XMLP_WRAPPER_CONTROL_DEPTH_OUTPUT_MATRIX      64
#define XMLP_WRAPPER_CONTROL_ADDR_INPUT_MATRIX_BASE   0x200
#define XMLP_WRAPPER_CONTROL_ADDR_INPUT_MATRIX_HIGH   0x3ff
#define XMLP_WRAPPER_CONTROL_WIDTH_INPUT_MATRIX       8
#define XMLP_WRAPPER_CONTROL_DEPTH_INPUT_MATRIX       448

