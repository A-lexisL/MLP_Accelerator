// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2024.2 (64-bit)
// Tool Version Limit: 2024.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2024 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef XMLP_MAXI_WRAPPER_H
#define XMLP_MAXI_WRAPPER_H

#ifdef __cplusplus
extern "C" {
#endif

/***************************** Include Files *********************************/
#ifndef __linux__
#include "xil_types.h"
#include "xil_assert.h"
#include "xstatus.h"
#include "xil_io.h"
#else
#include <stdint.h>
#include <assert.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <stddef.h>
#endif
#include "xmlp_maxi_wrapper_hw.h"

/**************************** Type Definitions ******************************/
#ifdef __linux__
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
#else
typedef struct {
#ifdef SDT
    char *Name;
#else
    u16 DeviceId;
#endif
    u64 Control_BaseAddress;
} XMlp_maxi_wrapper_Config;
#endif

typedef struct {
    u64 Control_BaseAddress;
    u32 IsReady;
} XMlp_maxi_wrapper;

typedef u32 word_type;

/***************** Macros (Inline Functions) Definitions *********************/
#ifndef __linux__
#define XMlp_maxi_wrapper_WriteReg(BaseAddress, RegOffset, Data) \
    Xil_Out32((BaseAddress) + (RegOffset), (u32)(Data))
#define XMlp_maxi_wrapper_ReadReg(BaseAddress, RegOffset) \
    Xil_In32((BaseAddress) + (RegOffset))
#else
#define XMlp_maxi_wrapper_WriteReg(BaseAddress, RegOffset, Data) \
    *(volatile u32*)((BaseAddress) + (RegOffset)) = (u32)(Data)
#define XMlp_maxi_wrapper_ReadReg(BaseAddress, RegOffset) \
    *(volatile u32*)((BaseAddress) + (RegOffset))

#define Xil_AssertVoid(expr)    assert(expr)
#define Xil_AssertNonvoid(expr) assert(expr)

#define XST_SUCCESS             0
#define XST_DEVICE_NOT_FOUND    2
#define XST_OPEN_DEVICE_FAILED  3
#define XIL_COMPONENT_IS_READY  1
#endif

/************************** Function Prototypes *****************************/
#ifndef __linux__
#ifdef SDT
int XMlp_maxi_wrapper_Initialize(XMlp_maxi_wrapper *InstancePtr, UINTPTR BaseAddress);
XMlp_maxi_wrapper_Config* XMlp_maxi_wrapper_LookupConfig(UINTPTR BaseAddress);
#else
int XMlp_maxi_wrapper_Initialize(XMlp_maxi_wrapper *InstancePtr, u16 DeviceId);
XMlp_maxi_wrapper_Config* XMlp_maxi_wrapper_LookupConfig(u16 DeviceId);
#endif
int XMlp_maxi_wrapper_CfgInitialize(XMlp_maxi_wrapper *InstancePtr, XMlp_maxi_wrapper_Config *ConfigPtr);
#else
int XMlp_maxi_wrapper_Initialize(XMlp_maxi_wrapper *InstancePtr, const char* InstanceName);
int XMlp_maxi_wrapper_Release(XMlp_maxi_wrapper *InstancePtr);
#endif

void XMlp_maxi_wrapper_Start(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_IsDone(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_IsIdle(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_IsReady(XMlp_maxi_wrapper *InstancePtr);
void XMlp_maxi_wrapper_EnableAutoRestart(XMlp_maxi_wrapper *InstancePtr);
void XMlp_maxi_wrapper_DisableAutoRestart(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Get_return(XMlp_maxi_wrapper *InstancePtr);

void XMlp_maxi_wrapper_Set_command(XMlp_maxi_wrapper *InstancePtr, u32 Data);
u32 XMlp_maxi_wrapper_Get_command(XMlp_maxi_wrapper *InstancePtr);
void XMlp_maxi_wrapper_Set_input_ddr(XMlp_maxi_wrapper *InstancePtr, u64 Data);
u64 XMlp_maxi_wrapper_Get_input_ddr(XMlp_maxi_wrapper *InstancePtr);
void XMlp_maxi_wrapper_Set_output_ddr(XMlp_maxi_wrapper *InstancePtr, u64 Data);
u64 XMlp_maxi_wrapper_Get_output_ddr(XMlp_maxi_wrapper *InstancePtr);
void XMlp_maxi_wrapper_Set_sample_count(XMlp_maxi_wrapper *InstancePtr, u32 Data);
u32 XMlp_maxi_wrapper_Get_sample_count(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Get_weight_matrix1_BaseAddress(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Get_weight_matrix1_HighAddress(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Get_weight_matrix1_TotalBytes(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Get_weight_matrix1_BitWidth(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Get_weight_matrix1_Depth(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Write_weight_matrix1_Words(XMlp_maxi_wrapper *InstancePtr, int offset, word_type *data, int length);
u32 XMlp_maxi_wrapper_Read_weight_matrix1_Words(XMlp_maxi_wrapper *InstancePtr, int offset, word_type *data, int length);
u32 XMlp_maxi_wrapper_Write_weight_matrix1_Bytes(XMlp_maxi_wrapper *InstancePtr, int offset, char *data, int length);
u32 XMlp_maxi_wrapper_Read_weight_matrix1_Bytes(XMlp_maxi_wrapper *InstancePtr, int offset, char *data, int length);
u32 XMlp_maxi_wrapper_Get_weight_matrix2_BaseAddress(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Get_weight_matrix2_HighAddress(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Get_weight_matrix2_TotalBytes(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Get_weight_matrix2_BitWidth(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Get_weight_matrix2_Depth(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_Write_weight_matrix2_Words(XMlp_maxi_wrapper *InstancePtr, int offset, word_type *data, int length);
u32 XMlp_maxi_wrapper_Read_weight_matrix2_Words(XMlp_maxi_wrapper *InstancePtr, int offset, word_type *data, int length);
u32 XMlp_maxi_wrapper_Write_weight_matrix2_Bytes(XMlp_maxi_wrapper *InstancePtr, int offset, char *data, int length);
u32 XMlp_maxi_wrapper_Read_weight_matrix2_Bytes(XMlp_maxi_wrapper *InstancePtr, int offset, char *data, int length);

void XMlp_maxi_wrapper_InterruptGlobalEnable(XMlp_maxi_wrapper *InstancePtr);
void XMlp_maxi_wrapper_InterruptGlobalDisable(XMlp_maxi_wrapper *InstancePtr);
void XMlp_maxi_wrapper_InterruptEnable(XMlp_maxi_wrapper *InstancePtr, u32 Mask);
void XMlp_maxi_wrapper_InterruptDisable(XMlp_maxi_wrapper *InstancePtr, u32 Mask);
void XMlp_maxi_wrapper_InterruptClear(XMlp_maxi_wrapper *InstancePtr, u32 Mask);
u32 XMlp_maxi_wrapper_InterruptGetEnabled(XMlp_maxi_wrapper *InstancePtr);
u32 XMlp_maxi_wrapper_InterruptGetStatus(XMlp_maxi_wrapper *InstancePtr);

#ifdef __cplusplus
}
#endif

#endif
