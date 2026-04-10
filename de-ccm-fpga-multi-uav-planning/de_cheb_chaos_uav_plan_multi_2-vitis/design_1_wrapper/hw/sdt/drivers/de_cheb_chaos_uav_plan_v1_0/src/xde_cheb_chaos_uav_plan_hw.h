// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2024.2.2 (64-bit)
// Tool Version Limit: 2024.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
// CTRL_BUS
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
// 0x10 : Data signal of start_x_final
//        bit 31~0 - start_x_final[31:0] (Read/Write)
// 0x14 : reserved
// 0x18 : Data signal of start_y_final
//        bit 31~0 - start_y_final[31:0] (Read/Write)
// 0x1c : reserved
// 0x20 : Data signal of target_x_final
//        bit 31~0 - target_x_final[31:0] (Read/Write)
// 0x24 : reserved
// 0x28 : Data signal of target_y_final
//        bit 31~0 - target_y_final[31:0] (Read/Write)
// 0x2c : reserved
// 0x30 : Data signal of population_size
//        bit 31~0 - population_size[31:0] (Read/Write)
// 0x34 : reserved
// 0x38 : Data signal of num_generations
//        bit 31~0 - num_generations[31:0] (Read/Write)
// 0x3c : reserved
// 0x40 : Data signal of num_dimensions
//        bit 31~0 - num_dimensions[31:0] (Read/Write)
// 0x44 : reserved
// 0x48 : Data signal of num_gen_seeds
//        bit 31~0 - num_gen_seeds[31:0] (Read/Write)
// 0x4c : reserved
// 0x50 : Data signal of num_pop_seeds
//        bit 31~0 - num_pop_seeds[31:0] (Read/Write)
// 0x54 : reserved
// 0x58 : Data signal of max_waypoints_per_dim
//        bit 31~0 - max_waypoints_per_dim[31:0] (Read/Write)
// 0x5c : reserved
// 0x60 : Data signal of beta_min
//        bit 31~0 - beta_min[31:0] (Read/Write)
// 0x64 : reserved
// 0x68 : Data signal of beta_max
//        bit 31~0 - beta_max[31:0] (Read/Write)
// 0x6c : reserved
// 0x70 : Data signal of pCR
//        bit 31~0 - pCR[31:0] (Read/Write)
// 0x74 : reserved
// 0x78 : Data signal of words_per_pkt
//        bit 31~0 - words_per_pkt[31:0] (Read/Write)
// 0x7c : reserved
// (SC = Self Clear, COR = Clear on Read, TOW = Toggle on Write, COH = Clear on Handshake)

#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_AP_CTRL                    0x00
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_GIE                        0x04
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_IER                        0x08
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_ISR                        0x0c
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_START_X_FINAL_DATA         0x10
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_START_X_FINAL_DATA         32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_START_Y_FINAL_DATA         0x18
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_START_Y_FINAL_DATA         32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_TARGET_X_FINAL_DATA        0x20
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_TARGET_X_FINAL_DATA        32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_TARGET_Y_FINAL_DATA        0x28
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_TARGET_Y_FINAL_DATA        32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_POPULATION_SIZE_DATA       0x30
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_POPULATION_SIZE_DATA       32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_GENERATIONS_DATA       0x38
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_NUM_GENERATIONS_DATA       32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_DIMENSIONS_DATA        0x40
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_NUM_DIMENSIONS_DATA        32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_GEN_SEEDS_DATA         0x48
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_NUM_GEN_SEEDS_DATA         32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_POP_SEEDS_DATA         0x50
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_NUM_POP_SEEDS_DATA         32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_MAX_WAYPOINTS_PER_DIM_DATA 0x58
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_MAX_WAYPOINTS_PER_DIM_DATA 32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_BETA_MIN_DATA              0x60
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_BETA_MIN_DATA              32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_BETA_MAX_DATA              0x68
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_BETA_MAX_DATA              32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_PCR_DATA                   0x70
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_PCR_DATA                   32
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_WORDS_PER_PKT_DATA         0x78
#define XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_BITS_WORDS_PER_PKT_DATA         32

