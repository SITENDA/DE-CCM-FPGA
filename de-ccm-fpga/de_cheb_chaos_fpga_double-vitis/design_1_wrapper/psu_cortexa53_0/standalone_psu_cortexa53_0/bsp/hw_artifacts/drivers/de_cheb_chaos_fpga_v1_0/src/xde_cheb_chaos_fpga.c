// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2024.2.2 (64-bit)
// Tool Version Limit: 2024.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xde_cheb_chaos_fpga.h"

/************************** Function Implementation *************************/
#ifndef __linux__
int XDe_cheb_chaos_fpga_CfgInitialize(XDe_cheb_chaos_fpga *InstancePtr, XDe_cheb_chaos_fpga_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Ctrl_bus_BaseAddress = ConfigPtr->Ctrl_bus_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XDe_cheb_chaos_fpga_Start(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_AP_CTRL) & 0x80;
    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_AP_CTRL, Data | 0x01);
}

u32 XDe_cheb_chaos_fpga_IsDone(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XDe_cheb_chaos_fpga_IsIdle(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XDe_cheb_chaos_fpga_IsReady(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XDe_cheb_chaos_fpga_EnableAutoRestart(XDe_cheb_chaos_fpga *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_AP_CTRL, 0x80);
}

void XDe_cheb_chaos_fpga_DisableAutoRestart(XDe_cheb_chaos_fpga *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_AP_CTRL, 0);
}

void XDe_cheb_chaos_fpga_Set_num_dimensions(XDe_cheb_chaos_fpga *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_NUM_DIMENSIONS_DATA, Data);
}

u32 XDe_cheb_chaos_fpga_Get_num_dimensions(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_NUM_DIMENSIONS_DATA);
    return Data;
}

void XDe_cheb_chaos_fpga_Set_population_size(XDe_cheb_chaos_fpga *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_POPULATION_SIZE_DATA, Data);
}

u32 XDe_cheb_chaos_fpga_Get_population_size(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_POPULATION_SIZE_DATA);
    return Data;
}

void XDe_cheb_chaos_fpga_Set_max_generations(XDe_cheb_chaos_fpga *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_MAX_GENERATIONS_DATA, Data);
}

u32 XDe_cheb_chaos_fpga_Get_max_generations(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_MAX_GENERATIONS_DATA);
    return Data;
}

void XDe_cheb_chaos_fpga_Set_words_per_pkt(XDe_cheb_chaos_fpga *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_WORDS_PER_PKT_DATA, Data);
}

u32 XDe_cheb_chaos_fpga_Get_words_per_pkt(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_WORDS_PER_PKT_DATA);
    return Data;
}

void XDe_cheb_chaos_fpga_Set_run_seed(XDe_cheb_chaos_fpga *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_RUN_SEED_DATA, Data);
}

u32 XDe_cheb_chaos_fpga_Get_run_seed(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_RUN_SEED_DATA);
    return Data;
}

void XDe_cheb_chaos_fpga_Set_func_id(XDe_cheb_chaos_fpga *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_FUNC_ID_DATA, Data);
}

u32 XDe_cheb_chaos_fpga_Get_func_id(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_FUNC_ID_DATA);
    return Data;
}

void XDe_cheb_chaos_fpga_Set_beta_min(XDe_cheb_chaos_fpga *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_BETA_MIN_DATA, Data);
}

u32 XDe_cheb_chaos_fpga_Get_beta_min(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_BETA_MIN_DATA);
    return Data;
}

void XDe_cheb_chaos_fpga_Set_beta_max(XDe_cheb_chaos_fpga *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_BETA_MAX_DATA, Data);
}

u32 XDe_cheb_chaos_fpga_Get_beta_max(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_BETA_MAX_DATA);
    return Data;
}

void XDe_cheb_chaos_fpga_Set_pCR(XDe_cheb_chaos_fpga *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_PCR_DATA, Data);
}

u32 XDe_cheb_chaos_fpga_Get_pCR(XDe_cheb_chaos_fpga *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_PCR_DATA);
    return Data;
}

void XDe_cheb_chaos_fpga_InterruptGlobalEnable(XDe_cheb_chaos_fpga *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_GIE, 1);
}

void XDe_cheb_chaos_fpga_InterruptGlobalDisable(XDe_cheb_chaos_fpga *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_GIE, 0);
}

void XDe_cheb_chaos_fpga_InterruptEnable(XDe_cheb_chaos_fpga *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_IER);
    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_IER, Register | Mask);
}

void XDe_cheb_chaos_fpga_InterruptDisable(XDe_cheb_chaos_fpga *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_IER);
    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_IER, Register & (~Mask));
}

void XDe_cheb_chaos_fpga_InterruptClear(XDe_cheb_chaos_fpga *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_fpga_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_ISR, Mask);
}

u32 XDe_cheb_chaos_fpga_InterruptGetEnabled(XDe_cheb_chaos_fpga *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_IER);
}

u32 XDe_cheb_chaos_fpga_InterruptGetStatus(XDe_cheb_chaos_fpga *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XDe_cheb_chaos_fpga_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_ISR);
}

