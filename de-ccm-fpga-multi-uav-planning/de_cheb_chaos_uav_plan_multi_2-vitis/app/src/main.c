/******************************************************************************
* Copyright (C) 2010 - 2022 Xilinx, Inc.  All rights reserved.
* Copyright (C) 2022 - 2023 Advanced Micro Devices, Inc.  All rights reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/

/*****************************************************************************/
/**
 *
 * @file xaxidma_example_sg_poll.c
 *
 * This file demonstrates how to use the xaxidma driver on the Xilinx AXI
 * DMA core (AXIDMA) to transfer packets in polling mode when the AXIDMA
 * core is configured in Scatter Gather Mode.
 *
 * This code assumes a loopback hardware widget is connected to the AXI DMA
 * core for data packet loopback.
 *
 * To see the debug print, you need a Uart16550 or uartlite in your system,
 * and please set "-DDEBUG" in your compiler options. You need to rebuild your
 * software executable.
 *
 *
 * <pre>
 * MODIFICATION HISTORY:
 *
 * Ver   Who  Date     Changes
 * ----- ---- -------- -------------------------------------------------------
 * 1.00a jz   05/17/10 First release
 * 2.00a jz   08/10/10 Second release, added in xaxidma_g.c, xaxidma_sinit.c,
 *                     updated tcl file, added xaxidma_porting_guide.h, removed
 *                     workaround for endianness
 * 4.00a rkv  02/22/11 Name of the file has been changed for naming consistency
 *       	       	   Added interrupt support for ARM.
 * 5.00a srt  03/05/12 Added Flushing and Invalidation of Caches to fix CRs
 *		       		   648103, 648701.
 *		       		   Added V7 DDR Base Address to fix CR 649405.
 * 6.00a srt  03/27/12 Changed API calls to support MCDMA driver.
 * 7.00a srt  06/18/12 API calls are reverted back for backward compatibility.
 * 7.01a srt  11/02/12 Buffer sizes (Tx and Rx) are modified to meet maximum
 *		       DDR memory limit of the h/w system built with Area mode
 * 7.02a srt  03/01/13 Updated DDR base address for IPI designs (CR 703656).
 * 9.1   adk  01/07/16 Updated DDR base address for Ultrascale (CR 799532) and
 *		       removed the defines for S6/V6.
 * 9.2   vak  15/04/16 Fixed compilation warnings in th example
 * 9.3   ms   01/23/17 Modified xil_printf statement in main function to
 *                     ensure that "Successfully ran" and "Failed" strings are
 *                     available in all examples. This is a fix for CR-965028.
 * 9.9   rsp  01/21/19 Fix use of #elif check in deriving DDR_BASE_ADDR.
 * 9.10  rsp  09/17/19 Fix cache maintenance ops for source and dest buffer.
 * 9.14  sk   03/08/22 Delete DDR memory limits comments as they are not
 * 		       relevant to this driver version.
 * 9.15  sa   08/12/22 Updated the example to use latest MIG cannoical define
 * 		       i.e XPAR_MIG_0_C0_DDR4_MEMORY_MAP_BASEADDR.
 * 9.16  sa   09/29/22 Fix infinite loops in the example.
 * </pre>
 *
 * ***************************************************************************
 */
/***************************** Include Files *********************************/
#include "TX_RX_Setup.h"
#include "xaxidma.h"
#include "xparameters.h"
#include "sleep.h"

#include "main.h"
#include "uav_de_ip_regs.h"
#include "data_receiver_functions.h"
#include "helper_funcs.h"
#include "printers.h"
#include "export_to_csv.h"
#include "ConfigureDEChebChaos.h"
#include "initial_dma_setup.h"
#include "globals.h"
#include "SetupSearchSpace.h"
#include "PackData.h"

/*****************************************************************************/
/**
*
* Main function
*
* This function is the main entry of the tests on DMA core. It sets up
* DMA engine to be ready to receive and send packets, then a packet is
* transmitted and will be verified after it is received via the DMA loopback
* widget.
*
* @param	None
*
* @return
*		- XST_SUCCESS if test passes
*		- XST_FAILURE if test fails.
*
* @note		None.
*
******************************************************************************/
int main(void)
{
    xil_printf("\r\n--- Entering main() --- \r\n");

    int Status;
    unsigned int num_vertices = 0;
    unsigned int num_obstacles = 0;
    unsigned int num_dimensions = 0;
    uint32_t total_init_bytes = 0;
    uint32_t total_init_words = 0;

    FRESULT fres = f_mount(&fatfs, "0:/", 1);
    if (fres != FR_OK) {
        xil_printf("Mount failed\r\n");
        return XST_FAILURE;
    }

    build_run_paths(POPULATION_SIZE, RUN_ID);

    u32 time_seed = get_time_seed();
    double T0_equivalent = compute_T0_equivalent(CPU_TIMER_FREQUENCY);

    initial_dma_setup(&Status, &AxiDma);

    setup_search_space(&num_obstacles, &num_vertices, &num_dimensions);

    build_dimension_offsets(num_dimensions);

    // ============================================================
    // INIT STREAM BASE (128-bit words now)
    // ============================================================
    Status = PackData(time_seed, num_dimensions, &total_init_words, &total_init_bytes);

    Status = RxSetup(
        &AxiDma,
        RX_BD_SPACE_BASE,
        RX_BD_SPACE_HIGH,
        RX_BUFFER_BASE,
        BD_BUF_SIZE,  // Use a fixed size here, NOT total_init_bytes
        XAXIDMA_BD_MINIMUM_ALIGNMENT,
        1, 0
    );

	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

    //--------------------------------------------------
    // Configure and Start HLS IP
    //--------------------------------------------------
    configure_de_cheb_chaos(start_x, start_y, target_x, target_y, num_dimensions, total_init_words, T0_equivalent, &AxiDma);


    // Status = TxSetup(&AxiDma);
    Status = TxSetup(
        &AxiDma,
        TX_BD_SPACE_BASE,
        TX_BD_SPACE_HIGH,
        XAXIDMA_BD_MINIMUM_ALIGNMENT,
        1,      // coalesce
        0       // delay
    );

	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

	volatile u32 *hls = (u32 *)HLS_IP_BASE_ADDR;

    // Clear ap_done
    // Read once to clear ap_done (auto-clear behavior)
    volatile u32 tmp = hls[UAV_DE_ADDR_AP_CTRL/4];

    // ------------------------------------
    // 1. Start IP
    // ------------------------------------
    hls[UAV_DE_ADDR_AP_CTRL/4] = 0x01;

    // ------------------------------------
    // 2. Start timer (BEST POSITION)
    // ------------------------------------
    uint64_t start_cycles = read_cpu_counter();

    // ------------------------------------
    // 3. Send data → triggers execution
    // ------------------------------------
    Status = SendPacket(&AxiDma, (void *)INIT_STREAM_DDR_BASE, total_init_bytes);

    if (Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // ------------------------------------
    // 4. Wait for completion
    // ------------------------------------
    while ((hls[UAV_DE_ADDR_AP_CTRL/4] & 0x2) == 0);

    // ------------------------------------
    // 5. Stop timer
    // ------------------------------------
    uint64_t end_cycles = read_cpu_counter();

    uint64_t elapsed_cycles = end_cycles - start_cycles;

    double elapsed_time = (double)elapsed_cycles / CPU_TIMER_FREQUENCY;

    xil_printf("⏱️ IP Execution Cycles: %llu\r\n", elapsed_cycles);
    xil_printf("⏱️ IP Execution Time: %f sec\r\n", elapsed_time);
    double normalized_time = elapsed_time / T0_equivalent;
    print_float_high_precision("   Normalized Time: ", normalized_time);
    xil_printf("\r\n\r\n");

    save_run_metadata(
        RUN_META,
        time_seed,
        start_x,
        start_y,
        target_x,
        target_y,
        num_dimensions,
        total_init_words,
        T0_equivalent,
        elapsed_cycles,
        elapsed_time,
        normalized_time
    );

	if (Status != XST_SUCCESS) { return XST_FAILURE; }

    receive_data_from_rx(num_dimensions, POPULATION_SIZE);

    if (Status != XST_SUCCESS) { xil_printf("AXI DMA SG Polling Example Failed\r\n"); return XST_FAILURE; }

    xil_printf("Successfully ran AXI DMA SG Polling Example\r\n");

    export_to_csv(num_dimensions);

    f_mount(NULL, "0:/", 0);
    xil_printf("💾 SD1 unmounted cleanly after loading.\r\n");

    xil_printf("--- Exiting main() --- \r\n");
    
    if (Status != XST_SUCCESS) { return XST_FAILURE; }

    return XST_SUCCESS;
}

