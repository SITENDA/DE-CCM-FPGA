// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2024.2.2 (64-bit)
// Tool Version Limit: 2024.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef XDE_CHEB_CHAOS_FPGA_H
#define XDE_CHEB_CHAOS_FPGA_H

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
#include "xde_cheb_chaos_fpga_hw.h"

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
    u64 Ctrl_bus_BaseAddress;
} XDe_cheb_chaos_fpga_Config;
#endif

typedef struct {
    u64 Ctrl_bus_BaseAddress;
    u32 IsReady;
} XDe_cheb_chaos_fpga;

typedef u32 word_type;

/***************** Macros (Inline Functions) Definitions *********************/
#ifndef __linux__
#define XDe_cheb_chaos_fpga_WriteReg(BaseAddress, RegOffset, Data) \
    Xil_Out32((BaseAddress) + (RegOffset), (u32)(Data))
#define XDe_cheb_chaos_fpga_ReadReg(BaseAddress, RegOffset) \
    Xil_In32((BaseAddress) + (RegOffset))
#else
#define XDe_cheb_chaos_fpga_WriteReg(BaseAddress, RegOffset, Data) \
    *(volatile u32*)((BaseAddress) + (RegOffset)) = (u32)(Data)
#define XDe_cheb_chaos_fpga_ReadReg(BaseAddress, RegOffset) \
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
int XDe_cheb_chaos_fpga_Initialize(XDe_cheb_chaos_fpga *InstancePtr, UINTPTR BaseAddress);
XDe_cheb_chaos_fpga_Config* XDe_cheb_chaos_fpga_LookupConfig(UINTPTR BaseAddress);
#else
int XDe_cheb_chaos_fpga_Initialize(XDe_cheb_chaos_fpga *InstancePtr, u16 DeviceId);
XDe_cheb_chaos_fpga_Config* XDe_cheb_chaos_fpga_LookupConfig(u16 DeviceId);
#endif
int XDe_cheb_chaos_fpga_CfgInitialize(XDe_cheb_chaos_fpga *InstancePtr, XDe_cheb_chaos_fpga_Config *ConfigPtr);
#else
int XDe_cheb_chaos_fpga_Initialize(XDe_cheb_chaos_fpga *InstancePtr, const char* InstanceName);
int XDe_cheb_chaos_fpga_Release(XDe_cheb_chaos_fpga *InstancePtr);
#endif

void XDe_cheb_chaos_fpga_Start(XDe_cheb_chaos_fpga *InstancePtr);
u32 XDe_cheb_chaos_fpga_IsDone(XDe_cheb_chaos_fpga *InstancePtr);
u32 XDe_cheb_chaos_fpga_IsIdle(XDe_cheb_chaos_fpga *InstancePtr);
u32 XDe_cheb_chaos_fpga_IsReady(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_EnableAutoRestart(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_DisableAutoRestart(XDe_cheb_chaos_fpga *InstancePtr);

void XDe_cheb_chaos_fpga_Set_num_dimensions(XDe_cheb_chaos_fpga *InstancePtr, u32 Data);
u32 XDe_cheb_chaos_fpga_Get_num_dimensions(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_Set_population_size(XDe_cheb_chaos_fpga *InstancePtr, u32 Data);
u32 XDe_cheb_chaos_fpga_Get_population_size(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_Set_max_generations(XDe_cheb_chaos_fpga *InstancePtr, u32 Data);
u32 XDe_cheb_chaos_fpga_Get_max_generations(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_Set_words_per_pkt(XDe_cheb_chaos_fpga *InstancePtr, u32 Data);
u32 XDe_cheb_chaos_fpga_Get_words_per_pkt(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_Set_run_seed(XDe_cheb_chaos_fpga *InstancePtr, u32 Data);
u32 XDe_cheb_chaos_fpga_Get_run_seed(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_Set_func_id(XDe_cheb_chaos_fpga *InstancePtr, u32 Data);
u32 XDe_cheb_chaos_fpga_Get_func_id(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_Set_beta_min(XDe_cheb_chaos_fpga *InstancePtr, u32 Data);
u32 XDe_cheb_chaos_fpga_Get_beta_min(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_Set_beta_max(XDe_cheb_chaos_fpga *InstancePtr, u32 Data);
u32 XDe_cheb_chaos_fpga_Get_beta_max(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_Set_pCR(XDe_cheb_chaos_fpga *InstancePtr, u32 Data);
u32 XDe_cheb_chaos_fpga_Get_pCR(XDe_cheb_chaos_fpga *InstancePtr);

void XDe_cheb_chaos_fpga_InterruptGlobalEnable(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_InterruptGlobalDisable(XDe_cheb_chaos_fpga *InstancePtr);
void XDe_cheb_chaos_fpga_InterruptEnable(XDe_cheb_chaos_fpga *InstancePtr, u32 Mask);
void XDe_cheb_chaos_fpga_InterruptDisable(XDe_cheb_chaos_fpga *InstancePtr, u32 Mask);
void XDe_cheb_chaos_fpga_InterruptClear(XDe_cheb_chaos_fpga *InstancePtr, u32 Mask);
u32 XDe_cheb_chaos_fpga_InterruptGetEnabled(XDe_cheb_chaos_fpga *InstancePtr);
u32 XDe_cheb_chaos_fpga_InterruptGetStatus(XDe_cheb_chaos_fpga *InstancePtr);

#ifdef __cplusplus
}
#endif

#endif
