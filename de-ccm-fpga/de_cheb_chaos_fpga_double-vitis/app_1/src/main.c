// /******************************************************************************
//  * File: main.c for the running the de_chebyshev_chaos_1024 IP.
//  * Description:
//  *   MPSoC Host Test for DE Chebyshev Chaos 1024 (Simplified Validation)
//  *
//  *   This program:
//  *     1. Generates On Chip Chebyshev Chaod Map → CHAOS_SEQ BRAM
//  *     2. Initializes LB/UB/POP/Parent Cost BRAMs
//  *     3. Starts the HLS IP (autonomous run)
//  *     4. Waits for DMA to capture full AXI stream output
//  *     5. Saves/prints streamed chaos, population, and cost data
//  *
//  * Author: Amos — Dec 5th 2025
//  ******************************************************************************/

#include "xil_printf.h"
#include "xparameters.h"
#include <stdio.h>
#include <string.h>
#include "xiltimer.h"
#include "de_chebyshev_chaos_funcs.h"

/* --------------------------------------------------------------------------
 * Replace previous ChaoticSeqDDR definition with an in-process buffer.
 * This places the buffer in the program's writable RAM (which is DDR).
 * -------------------------------------------------------------------------- */
#define MAX_FILE_SIZE_BYTES (16U * 1024U * 1024U) // 16 MB

/* Aligned buffer in .bss (in DDR where your baremetal runs). */
static uint8_t chaotic_ddr_buf[MAX_FILE_SIZE_BYTES]
    __attribute__((aligned(64)));

#define ChaoticSeqDDR ((double *)chaotic_ddr_buf)

/* --------------------------------------------------------------------------
 * Global Variables
 * -------------------------------------------------------------------------- */
u8 DestinationAddress[8 * 1024] __attribute__((aligned(32)));
u8 SourceAddress[8 * 1024] __attribute__((aligned(32)));

/*****************************************************************************/
/*****************************************************************************/

int main()
{
    xil_printf("\r\n--- DMA CONFIG CHECK ---\r\n");
    xil_printf("TOTAL_WORDS      = %u\r\n", TOTAL_WORDS);
    xil_printf("WORDS_PER_PKT    = %u\r\n", WORDS_PER_PKT);
    xil_printf("BD_NUM_EXACT     = %u\r\n", BD_NUM_EXACT);
    xil_printf("BD_NUM_PADDED    = %u\r\n", BD_NUM_PADDED);
    xil_printf("BD_NUM (Power2)  = %u\r\n", BD_NUM);
    xil_printf("TOTAL_BYTES      = %u\r\n", TOTAL_BYTES);
    xil_printf("------------------------\r\n");
    double T0_equivalent = compute_T0_equivalent();
    xil_printf("T0_equivalent = ");
    print_float_high_precision("", T0_equivalent);
    xil_printf("\r\n");


    for (unsigned int func_id = 0; func_id < NUMBER_OF_COST_FUNCTIONS; func_id ++) {
        for (unsigned int run_id = 0; run_id < 10; run_id++) {

            const char* func_name = get_cost_function_name(func_id);

            u32 time_seed = get_time_seed();

            xil_printf("\r\n=============================================\r\n");
            xil_printf("▶ Running Function %u (%s) — Run %u\r\n", func_id, func_name, run_id);
            xil_printf("Seed: %u\r\n", time_seed);
            xil_printf("=============================================\r\n");

            // Generate → Write → Verify Chebyshev Chaos directly to BRAM
            if (LoadChebyshevSequence_To_BRAM(
                    ChaoticSeqDDR,     // DDR buffer pointer (already defined in your code)
                    MAX_GENERATIONS,   // e.g., 1024
                    time_seed,         // for random initial x
                    0.0                // ignored unless seed == 0
                ) != XST_SUCCESS)
            {
                xil_printf("❌ Failed to load Chebyshev chaos sequence.\r\n");
            }
            else
            {
                xil_printf("===========================================================================================================\r\n");
                xil_printf("✅ Chebyshev chaos sequence loaded to BRAM for function %u (%s) — Run %u\r\n", func_id, func_name, run_id);
                xil_printf("===========================================================================================================\r\n");
            }

            // Ensure coherence before PL reads
            Xil_DCacheFlushRange((UINTPTR)XPAR_PARENT_POP_BRAM_BASEADDR,
                                POPULATION_SIZE * NUM_DIMENSIONS * sizeof(float));
            Xil_DCacheFlushRange((UINTPTR)XPAR_PARENT_COST_BRAM_BASEADDR,
                                POPULATION_SIZE * sizeof(float));

            // xil_printf("✅ BRAM initialization complete.\r\n");

            // 3. Initialize DMA + HLS IP Configuration
            init_rx_buffer_descriptors(RX_BD_SPACE_BASE, RX_BUFF_BASE, BD_NUM, BD_SIZE,
                                        TOTAL_BYTES, PKT_LENGTH);

            // xil_printf(
            //     "BD_NUM_EXACT = %u, BD_NUM (allocated) = %u, last_bd_index = %u\r\n",
            //     BD_NUM_EXACT, BD_NUM, (BD_NUM_EXACT - 1));
            // xil_printf("TOTAL_WORDS = %u, WORDS_PER_PKT = %u, TOTAL_BYTES = %u\r\n",
            //             TOTAL_WORDS, WORDS_PER_PKT, TOTAL_BYTES);

            init_axi_dma_s2mm(DMA_BASE_ADDR, RX_BD_SPACE_BASE);

            // xil_printf("\r\n===============================================\r\n");
            // xil_printf(" ▶ Running function all functions\r\n");
            // xil_printf("===============================================\r\n");

            // Flush cache to make sure BRAMs coherent
            Xil_DCacheFlush();

            // Configure and start the IP for this function
            // new call - pass runs (MAX_RUNS_PER_FUNC is defined in your header)
            //func_id to be passed in as a cmd line arg
            configure_and_start_de_chebyshev_chaos_1025(
                HLS_IP_BASE_ADDR, NUM_DIMENSIONS, POPULATION_SIZE, MAX_GENERATIONS,
                WORDS_PER_PKT, time_seed, func_id, BETA_MIN, BETA_MAX, PCR_VALUE); // func_type
                // Measure only internal IP execution time
            uint64_t elapsed_cycles = measure_ip_execution_cycles(HLS_IP_BASE_ADDR);

            // Start DMA and wait for completion (this is the synchronous bottleneck)
            // pass BD_NUM_EXACT (the number of used descriptors), not BD_NUM (allocated
            // power-of-two)
            start_and_wait_dma_s2mm(DMA_BASE_ADDR, HLS_IP_BASE_ADDR,
                                    HLS_CTRL_ADDR_AP_CTRL,
                                    RX_BD_SPACE_BASE, BD_SIZE, BD_NUM_EXACT,
                                    TIMEOUT_LIMIT);

            // 3️⃣ CALCULATE AND PRINT TIME
            double elapsed_time_sec = (double)elapsed_cycles / CPU_TIMER_FREQUENCY;

            // xil_printf("✅ DMA transfer completed for all functions\r\n");
            // xil_printf("\r\n-----------------------------------------------\r\n");
            // xil_printf("⏱️ IP Execution Time (Host Wall-Clock):\r\n");
            xil_printf("⏱ Timing for %s (run %u):\r\n", func_name, run_id);
            xil_printf("   Cycles Elapsed: %llu\r\n", elapsed_cycles);
            print_float_high_precision("   Time (Seconds): ", elapsed_time_sec);
            double normalized_time = elapsed_time_sec / T0_equivalent;
            print_float_high_precision("   Normalized Time: ", normalized_time);
            xil_printf("\r\n");
            xil_printf("\r\n");


            // xil_printf("-----------------------------------------------\r\n");

            // Decode and store results (append function name to CSV filename)

            read_and_decode_dma_stream_csv(DMA_BASE_ADDR, RX_BUFF_BASE, TOTAL_BYTES,
                                        TOTAL_WORDS, WORDS_PER_PKT, BD_NUM);

        }   
    }
}