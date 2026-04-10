// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2024.2.2 (64-bit)
// Tool Version Limit: 2024.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xde_cheb_chaos_uav_plan.h"

/************************** Function Implementation *************************/
#ifndef __linux__
int XDe_cheb_chaos_uav_plan_CfgInitialize(XDe_cheb_chaos_uav_plan *InstancePtr, XDe_cheb_chaos_uav_plan_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Ctrl_bus_BaseAddress = ConfigPtr->Ctrl_bus_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XDe_cheb_chaos_uav_plan_Start(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_AP_CTRL) & 0x80;
    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_AP_CTRL, Data | 0x01);
}

u32 XDe_cheb_chaos_uav_plan_IsDone(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XDe_cheb_chaos_uav_plan_IsIdle(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XDe_cheb_chaos_uav_plan_IsReady(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XDe_cheb_chaos_uav_plan_EnableAutoRestart(XDe_cheb_chaos_uav_plan *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_AP_CTRL, 0x80);
}

void XDe_cheb_chaos_uav_plan_DisableAutoRestart(XDe_cheb_chaos_uav_plan *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_AP_CTRL, 0);
}

void XDe_cheb_chaos_uav_plan_Set_start_x_final(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_START_X_FINAL_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_start_x_final(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_START_X_FINAL_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_start_y_final(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_START_Y_FINAL_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_start_y_final(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_START_Y_FINAL_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_target_x_final(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_TARGET_X_FINAL_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_target_x_final(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_TARGET_X_FINAL_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_target_y_final(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_TARGET_Y_FINAL_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_target_y_final(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_TARGET_Y_FINAL_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_population_size(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_POPULATION_SIZE_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_population_size(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_POPULATION_SIZE_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_num_generations(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_GENERATIONS_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_num_generations(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_GENERATIONS_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_num_dimensions(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_DIMENSIONS_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_num_dimensions(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_DIMENSIONS_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_num_gen_seeds(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_GEN_SEEDS_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_num_gen_seeds(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_GEN_SEEDS_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_num_pop_seeds(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_POP_SEEDS_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_num_pop_seeds(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_POP_SEEDS_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_max_waypoints_per_dim(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_MAX_WAYPOINTS_PER_DIM_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_max_waypoints_per_dim(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_MAX_WAYPOINTS_PER_DIM_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_beta_min(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_BETA_MIN_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_beta_min(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_BETA_MIN_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_beta_max(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_BETA_MAX_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_beta_max(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_BETA_MAX_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_pCR(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_PCR_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_pCR(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_PCR_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_Set_words_per_pkt(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_WORDS_PER_PKT_DATA, Data);
}

u32 XDe_cheb_chaos_uav_plan_Get_words_per_pkt(XDe_cheb_chaos_uav_plan *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_WORDS_PER_PKT_DATA);
    return Data;
}

void XDe_cheb_chaos_uav_plan_InterruptGlobalEnable(XDe_cheb_chaos_uav_plan *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_GIE, 1);
}

void XDe_cheb_chaos_uav_plan_InterruptGlobalDisable(XDe_cheb_chaos_uav_plan *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_GIE, 0);
}

void XDe_cheb_chaos_uav_plan_InterruptEnable(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_IER);
    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_IER, Register | Mask);
}

void XDe_cheb_chaos_uav_plan_InterruptDisable(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_IER);
    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_IER, Register & (~Mask));
}

void XDe_cheb_chaos_uav_plan_InterruptClear(XDe_cheb_chaos_uav_plan *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XDe_cheb_chaos_uav_plan_WriteReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_ISR, Mask);
}

u32 XDe_cheb_chaos_uav_plan_InterruptGetEnabled(XDe_cheb_chaos_uav_plan *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_IER);
}

u32 XDe_cheb_chaos_uav_plan_InterruptGetStatus(XDe_cheb_chaos_uav_plan *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XDe_cheb_chaos_uav_plan_ReadReg(InstancePtr->Ctrl_bus_BaseAddress, XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_ISR);
}

