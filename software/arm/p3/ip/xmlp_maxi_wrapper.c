// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2024.2 (64-bit)
// Tool Version Limit: 2024.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2024 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xmlp_maxi_wrapper.h"

/* Vitis passes __FILENAME__ as a character constant; Xil_Assert needs text. */
#undef __FILENAME__
#define __FILENAME__ __FILE__

/************************** Function Implementation *************************/
#ifndef __linux__
int XMlp_maxi_wrapper_CfgInitialize(XMlp_maxi_wrapper *InstancePtr, XMlp_maxi_wrapper_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Control_BaseAddress = ConfigPtr->Control_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XMlp_maxi_wrapper_Start(XMlp_maxi_wrapper *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_AP_CTRL) & 0x80;
    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_AP_CTRL, Data | 0x01);
}

u32 XMlp_maxi_wrapper_IsDone(XMlp_maxi_wrapper *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XMlp_maxi_wrapper_IsIdle(XMlp_maxi_wrapper *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XMlp_maxi_wrapper_IsReady(XMlp_maxi_wrapper *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XMlp_maxi_wrapper_EnableAutoRestart(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_AP_CTRL, 0x80);
}

void XMlp_maxi_wrapper_DisableAutoRestart(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_AP_CTRL, 0);
}

u32 XMlp_maxi_wrapper_Get_return(XMlp_maxi_wrapper *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_AP_RETURN);
    return Data;
}
void XMlp_maxi_wrapper_Set_command(XMlp_maxi_wrapper *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_COMMAND_DATA, Data);
}

u32 XMlp_maxi_wrapper_Get_command(XMlp_maxi_wrapper *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_COMMAND_DATA);
    return Data;
}

void XMlp_maxi_wrapper_Set_input_ddr(XMlp_maxi_wrapper *InstancePtr, u64 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_INPUT_DDR_DATA, (u32)(Data));
    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_INPUT_DDR_DATA + 4, (u32)(Data >> 32));
}

u64 XMlp_maxi_wrapper_Get_input_ddr(XMlp_maxi_wrapper *InstancePtr) {
    u64 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_INPUT_DDR_DATA);
    Data += (u64)XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_INPUT_DDR_DATA + 4) << 32;
    return Data;
}

void XMlp_maxi_wrapper_Set_output_ddr(XMlp_maxi_wrapper *InstancePtr, u64 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_OUTPUT_DDR_DATA, (u32)(Data));
    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_OUTPUT_DDR_DATA + 4, (u32)(Data >> 32));
}

u64 XMlp_maxi_wrapper_Get_output_ddr(XMlp_maxi_wrapper *InstancePtr) {
    u64 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_OUTPUT_DDR_DATA);
    Data += (u64)XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_OUTPUT_DDR_DATA + 4) << 32;
    return Data;
}

void XMlp_maxi_wrapper_Set_sample_count(XMlp_maxi_wrapper *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_SAMPLE_COUNT_DATA, Data);
}

u32 XMlp_maxi_wrapper_Get_sample_count(XMlp_maxi_wrapper *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_SAMPLE_COUNT_DATA);
    return Data;
}

u32 XMlp_maxi_wrapper_Get_weight_matrix1_BaseAddress(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return (InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE);
}

u32 XMlp_maxi_wrapper_Get_weight_matrix1_HighAddress(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return (InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_HIGH);
}

u32 XMlp_maxi_wrapper_Get_weight_matrix1_TotalBytes(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return (XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_HIGH - XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE + 1);
}

u32 XMlp_maxi_wrapper_Get_weight_matrix1_BitWidth(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XMLP_MAXI_WRAPPER_CONTROL_WIDTH_WEIGHT_MATRIX1;
}

u32 XMlp_maxi_wrapper_Get_weight_matrix1_Depth(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XMLP_MAXI_WRAPPER_CONTROL_DEPTH_WEIGHT_MATRIX1;
}

u32 XMlp_maxi_wrapper_Write_weight_matrix1_Words(XMlp_maxi_wrapper *InstancePtr, int offset, word_type *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length)*4 > (XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_HIGH - XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(int *)(InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE + (offset + i)*4) = *(data + i);
    }
    return length;
}

u32 XMlp_maxi_wrapper_Read_weight_matrix1_Words(XMlp_maxi_wrapper *InstancePtr, int offset, word_type *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length)*4 > (XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_HIGH - XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(data + i) = *(int *)(InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE + (offset + i)*4);
    }
    return length;
}

u32 XMlp_maxi_wrapper_Write_weight_matrix1_Bytes(XMlp_maxi_wrapper *InstancePtr, int offset, char *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length) > (XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_HIGH - XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(char *)(InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE + offset + i) = *(data + i);
    }
    return length;
}

u32 XMlp_maxi_wrapper_Read_weight_matrix1_Bytes(XMlp_maxi_wrapper *InstancePtr, int offset, char *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length) > (XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_HIGH - XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(data + i) = *(char *)(InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE + offset + i);
    }
    return length;
}

u32 XMlp_maxi_wrapper_Get_weight_matrix2_BaseAddress(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return (InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE);
}

u32 XMlp_maxi_wrapper_Get_weight_matrix2_HighAddress(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return (InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_HIGH);
}

u32 XMlp_maxi_wrapper_Get_weight_matrix2_TotalBytes(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return (XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_HIGH - XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE + 1);
}

u32 XMlp_maxi_wrapper_Get_weight_matrix2_BitWidth(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XMLP_MAXI_WRAPPER_CONTROL_WIDTH_WEIGHT_MATRIX2;
}

u32 XMlp_maxi_wrapper_Get_weight_matrix2_Depth(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XMLP_MAXI_WRAPPER_CONTROL_DEPTH_WEIGHT_MATRIX2;
}

u32 XMlp_maxi_wrapper_Write_weight_matrix2_Words(XMlp_maxi_wrapper *InstancePtr, int offset, word_type *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length)*4 > (XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_HIGH - XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(int *)(InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE + (offset + i)*4) = *(data + i);
    }
    return length;
}

u32 XMlp_maxi_wrapper_Read_weight_matrix2_Words(XMlp_maxi_wrapper *InstancePtr, int offset, word_type *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length)*4 > (XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_HIGH - XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(data + i) = *(int *)(InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE + (offset + i)*4);
    }
    return length;
}

u32 XMlp_maxi_wrapper_Write_weight_matrix2_Bytes(XMlp_maxi_wrapper *InstancePtr, int offset, char *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length) > (XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_HIGH - XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(char *)(InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE + offset + i) = *(data + i);
    }
    return length;
}

u32 XMlp_maxi_wrapper_Read_weight_matrix2_Bytes(XMlp_maxi_wrapper *InstancePtr, int offset, char *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length) > (XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_HIGH - XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(data + i) = *(char *)(InstancePtr->Control_BaseAddress + XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE + offset + i);
    }
    return length;
}

void XMlp_maxi_wrapper_InterruptGlobalEnable(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_GIE, 1);
}

void XMlp_maxi_wrapper_InterruptGlobalDisable(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_GIE, 0);
}

void XMlp_maxi_wrapper_InterruptEnable(XMlp_maxi_wrapper *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_IER);
    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_IER, Register | Mask);
}

void XMlp_maxi_wrapper_InterruptDisable(XMlp_maxi_wrapper *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_IER);
    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_IER, Register & (~Mask));
}

void XMlp_maxi_wrapper_InterruptClear(XMlp_maxi_wrapper *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMlp_maxi_wrapper_WriteReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_ISR, Mask);
}

u32 XMlp_maxi_wrapper_InterruptGetEnabled(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_IER);
}

u32 XMlp_maxi_wrapper_InterruptGetStatus(XMlp_maxi_wrapper *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XMlp_maxi_wrapper_ReadReg(InstancePtr->Control_BaseAddress, XMLP_MAXI_WRAPPER_CONTROL_ADDR_ISR);
}

