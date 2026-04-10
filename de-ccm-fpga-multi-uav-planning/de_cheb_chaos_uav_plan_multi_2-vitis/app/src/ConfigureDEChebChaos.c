#include "ConfigureDEChebChaos.h"

void configure_de_cheb_chaos(
    double start_x,
    double start_y,
    double target_x,
    double target_y,

    int num_dimensions,
    uint32_t total_init_words,

    double T0_equivalent,

    XAxiDma* AxiDma
    )
{
    //--------------------------------------------------
    // Configure HLS IP
    //--------------------------------------------------
    union {
        float f;
        u32 i;
    } f2u;

    xil_printf("  • T0_equivalent           = %s\r\n\r\n", double_to_string(T0_equivalent));  
    
    xil_printf("⚙️ Configuring HLS IP...\r\n");

    // Example minimal config (adjust if needed)
    /* ---------------- UAV geometry ---------------- */
    // Convert start_x to 32-bit representation and write it
    f2u.f = start_x;
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_START_X_FINAL, f2u.i);

    // Convert start_y to 32-bit representation and write it
    f2u.f = start_y;
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_START_Y_FINAL, f2u.i);

    // Convert target_x to 32-bit representation and write it
    f2u.f = target_x;
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_TARGET_X_FINAL, f2u.i);

    // Convert target_y to 32-bit representation and write it
    f2u.f = target_y;
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_TARGET_Y_FINAL, f2u.i);

    // Convert beta_min to 32-bit representation and write it
    f2u.f = (float) BETA_MIN;
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_BETA_MIN, f2u.i);

    // Convert beta_max to 32-bit representation and write it
    f2u.f = (float) BETA_MAX;
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_BETA_MAX, f2u.i);

    // Convert crossover probability to 32-bit representation and write it
    f2u.f = (float) PCR_VALUE;
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_PCR, f2u.i);

    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_NUM_GENERATIONS, NUM_GENERATIONS);
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_NUM_DIMENSIONS, num_dimensions);
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_MAX_WAYPOINTS_PER_DIM, MAX_WAYPOINTS_PER_DIM);
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_POPULATION_SIZE, POPULATION_SIZE);
    
    // Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_WORDS_PER_PKT, WORDS_PER_PKT);
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_WORDS_PER_PKT, total_init_words);
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_NUM_GEN_SEEDS_DATA, MAX_GENERATIONS);
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_NUM_POP_SEEDS_DATA, MAX_POPULATION);

    // Print everything for verification
    xil_printf("  • num_generations         = %u\r\n", NUM_GENERATIONS);
    xil_printf("  • num_dimensions          = %u\r\n", num_dimensions);
    xil_printf("  • max_points_per_dim      = %u\r\n", MAX_WAYPOINTS_PER_DIM);
    xil_printf("  • population_size         = %u\r\n", POPULATION_SIZE);
    xil_printf("  • words_per_pkt           = %u\r\n", total_init_words);
    xil_printf("  • num_gen_seeds           = %u\r\n", MAX_GENERATIONS);
    xil_printf("  • num_pop_seeds           = %u\r\n", MAX_POPULATION);
    xil_printf("  • start_x                 = %s\r\n", float_to_string(start_x));
    xil_printf("  • start_y                 = %s\r\n", float_to_string(start_y));
    xil_printf("  • target_x                = %s\r\n", float_to_string(target_x));
    xil_printf("  • target_y                = %s\r\n\r\n", float_to_string(target_y));
    xil_printf("  • MaxTransferLen          = %u\r\n", XAxiDma_GetTxRing(AxiDma)->MaxTransferLen);

    xil_printf("✅ IP is configured.\r\n\r\n");

}