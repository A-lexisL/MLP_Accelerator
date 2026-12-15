// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2024.2 (64-bit)
// Tool Version Limit: 2024.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2024 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef __linux__

#include "xstatus.h"
#ifdef SDT
#include "xparameters.h"
#endif
#include "xmlp_maxi_wrapper.h"

extern XMlp_maxi_wrapper_Config XMlp_maxi_wrapper_ConfigTable[];

#ifdef SDT
XMlp_maxi_wrapper_Config *XMlp_maxi_wrapper_LookupConfig(UINTPTR BaseAddress) {
	XMlp_maxi_wrapper_Config *ConfigPtr = NULL;

	int Index;

	for (Index = (u32)0x0; XMlp_maxi_wrapper_ConfigTable[Index].Name != NULL; Index++) {
		if (!BaseAddress || XMlp_maxi_wrapper_ConfigTable[Index].Control_BaseAddress == BaseAddress) {
			ConfigPtr = &XMlp_maxi_wrapper_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XMlp_maxi_wrapper_Initialize(XMlp_maxi_wrapper *InstancePtr, UINTPTR BaseAddress) {
	XMlp_maxi_wrapper_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XMlp_maxi_wrapper_LookupConfig(BaseAddress);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XMlp_maxi_wrapper_CfgInitialize(InstancePtr, ConfigPtr);
}
#else
XMlp_maxi_wrapper_Config *XMlp_maxi_wrapper_LookupConfig(u16 DeviceId) {
	XMlp_maxi_wrapper_Config *ConfigPtr = NULL;

	int Index;

	for (Index = 0; Index < XPAR_XMLP_MAXI_WRAPPER_NUM_INSTANCES; Index++) {
		if (XMlp_maxi_wrapper_ConfigTable[Index].DeviceId == DeviceId) {
			ConfigPtr = &XMlp_maxi_wrapper_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XMlp_maxi_wrapper_Initialize(XMlp_maxi_wrapper *InstancePtr, u16 DeviceId) {
	XMlp_maxi_wrapper_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XMlp_maxi_wrapper_LookupConfig(DeviceId);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XMlp_maxi_wrapper_CfgInitialize(InstancePtr, ConfigPtr);
}
#endif

#endif

