// ================================================================
//  uav_de_ip_regs.h
// UAV DE IP – Stable AXI-Lite Register Aliases
// ================================================================

#ifndef UAV_DE_IP_REGS_H
#define UAV_DE_IP_REGS_H

#include <stdint.h>
#include "xde_cheb_chaos_uav_plan_hw.h"


/* ---------------- Control ---------------- */
#define UAV_DE_ADDR_AP_CTRL              XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_AP_CTRL

/* ---------------- Search space (m_axi offset) ---------------- */

/* ---------------- UAV geometry ---------------- */
#define UAV_DE_ADDR_START_X_FINAL              XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_START_X_FINAL_DATA
#define UAV_DE_ADDR_START_Y_FINAL              XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_START_Y_FINAL_DATA
#define UAV_DE_ADDR_TARGET_X_FINAL             XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_TARGET_X_FINAL_DATA
#define UAV_DE_ADDR_TARGET_Y_FINAL             XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_TARGET_Y_FINAL_DATA

/* ---------------- DE configuration ---------------- */
#define UAV_DE_ADDR_POPULATION_SIZE             XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_POPULATION_SIZE_DATA
#define UAV_DE_ADDR_NUM_GENERATIONS             XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_GENERATIONS_DATA
#define UAV_DE_ADDR_NUM_DIMENSIONS              XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_DIMENSIONS_DATA
#define UAV_DE_ADDR_NUM_GEN_SEEDS_DATA          XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_GEN_SEEDS_DATA
#define UAV_DE_ADDR_NUM_POP_SEEDS_DATA          XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_NUM_POP_SEEDS_DATA
#define UAV_DE_ADDR_MAX_WAYPOINTS_PER_DIM       XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_MAX_WAYPOINTS_PER_DIM_DATA

#define UAV_DE_ADDR_WORDS_PER_PKT               XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_WORDS_PER_PKT_DATA

/* ---------------- DE parameters ---------------- */
#define UAV_DE_ADDR_BETA_MIN             XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_BETA_MIN_DATA
#define UAV_DE_ADDR_BETA_MAX             XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_BETA_MAX_DATA
#define UAV_DE_ADDR_PCR                  XDE_CHEB_CHAOS_UAV_PLAN_CTRL_BUS_ADDR_PCR_DATA

#endif // UAV_DE_IP_REGS_H
