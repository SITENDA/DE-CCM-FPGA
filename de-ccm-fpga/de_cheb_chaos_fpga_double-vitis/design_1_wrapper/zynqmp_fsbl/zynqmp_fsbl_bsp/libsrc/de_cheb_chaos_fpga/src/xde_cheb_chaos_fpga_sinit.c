// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2024.2.2 (64-bit)
// Tool Version Limit: 2024.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef __linux__

#include "xstatus.h"
#ifdef SDT
#include "xparameters.h"
#endif
#include "xde_cheb_chaos_fpga.h"

extern XDe_cheb_chaos_fpga_Config XDe_cheb_chaos_fpga_ConfigTable[];

#ifdef SDT
XDe_cheb_chaos_fpga_Config *XDe_cheb_chaos_fpga_LookupConfig(UINTPTR BaseAddress) {
	XDe_cheb_chaos_fpga_Config *ConfigPtr = NULL;

	int Index;

	for (Index = (u32)0x0; XDe_cheb_chaos_fpga_ConfigTable[Index].Name != NULL; Index++) {
		if (!BaseAddress || XDe_cheb_chaos_fpga_ConfigTable[Index].Ctrl_bus_BaseAddress == BaseAddress) {
			ConfigPtr = &XDe_cheb_chaos_fpga_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XDe_cheb_chaos_fpga_Initialize(XDe_cheb_chaos_fpga *InstancePtr, UINTPTR BaseAddress) {
	XDe_cheb_chaos_fpga_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XDe_cheb_chaos_fpga_LookupConfig(BaseAddress);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XDe_cheb_chaos_fpga_CfgInitialize(InstancePtr, ConfigPtr);
}
#else
XDe_cheb_chaos_fpga_Config *XDe_cheb_chaos_fpga_LookupConfig(u16 DeviceId) {
	XDe_cheb_chaos_fpga_Config *ConfigPtr = NULL;

	int Index;

	for (Index = 0; Index < XPAR_XDE_CHEB_CHAOS_FPGA_NUM_INSTANCES; Index++) {
		if (XDe_cheb_chaos_fpga_ConfigTable[Index].DeviceId == DeviceId) {
			ConfigPtr = &XDe_cheb_chaos_fpga_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XDe_cheb_chaos_fpga_Initialize(XDe_cheb_chaos_fpga *InstancePtr, u16 DeviceId) {
	XDe_cheb_chaos_fpga_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XDe_cheb_chaos_fpga_LookupConfig(DeviceId);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XDe_cheb_chaos_fpga_CfgInitialize(InstancePtr, ConfigPtr);
}
#endif

#endif

