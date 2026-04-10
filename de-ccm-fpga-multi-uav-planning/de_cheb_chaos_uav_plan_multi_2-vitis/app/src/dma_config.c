// // =============================================================================
// // dma_config.c  (RX / S2MM only — synchronized with dma_config.h)
// // =============================================================================

// #include "dma_config.h"

// // -----------------------------------------------------------------------------
// // Simple delay
// // -----------------------------------------------------------------------------
// void delay_cycles(volatile int count)
// {
//     for (volatile int i = 0; i < count; i++) {
//         ;
//     }
// }

// /******************************************************************************
//  * Function: init_rx_buffer_descriptors
//  * ------------------------------------
//  * Initializes RX Buffer Descriptors (BDs) for AXI DMA Scatter-Gather mode.
//  *
//  * RX direction:
//  *   PL AXI-Stream  -->  AXI DMA S2MM  -->  DDR (OUTPUT_STREAM_DDR_BASE)
//  *
//  * Descriptor chain:
//  *   - Circular
//  *   - IOC only on the last *used* BD
//  *   - Packet-aligned except for final BD
//  *
//  * All sizing information is derived from dma_config.h
//  ******************************************************************************/
// void init_rx_buffer_descriptors(
//     u32 bd_base_addr,
//     u32 rx_buffer_base,
//     unsigned int num_descriptors,
//     unsigned int bd_size_bytes,
//     unsigned int total_bytes,
//     unsigned int pkt_length_bytes)
// {
//     xil_printf("\r\n=== RX BD INITIALIZATION (S2MM) ===\r\n");

//     volatile u32 *bd_ptr = (u32 *)bd_base_addr;

//     // -------------------------------------------------------------------------
//     // 1. Compute descriptor usage
//     // -------------------------------------------------------------------------
//     const unsigned int bd_used = BD_NUM_EXACT;
//     const unsigned int last_bd_index = bd_used - 1;

//     unsigned int words_in_last_bd =
//         TOTAL_OUTPUT_WORDS - (last_bd_index * WORDS_PER_PKT);

//     if (words_in_last_bd == 0)
//         words_in_last_bd = WORDS_PER_PKT;

//     unsigned int last_bd_bytes =
//         words_in_last_bd * OUTPUT_WORD_BYTES;

//     xil_printf(" RX descriptors used : %u\r\n", bd_used);
//     xil_printf(" RX last BD index    : %u\r\n", last_bd_index);
//     xil_printf(" RX last BD bytes    : %u\r\n", last_bd_bytes);
//     xil_printf(" RX total bytes      : %u\r\n", total_bytes);

//     // -------------------------------------------------------------------------
//     // 2. Cache maintenance
//     // -------------------------------------------------------------------------
//     Xil_DCacheInvalidateRange(
//         (UINTPTR)bd_base_addr,
//         bd_size_bytes * num_descriptors
//     );

//     Xil_DCacheInvalidateRange(
//         (UINTPTR)rx_buffer_base,
//         total_bytes
//     );

//     // -------------------------------------------------------------------------
//     // 3. Build circular BD chain
//     // -------------------------------------------------------------------------
//     u32 curr_buf_addr = rx_buffer_base;

//     for (unsigned int i = 0; i < num_descriptors; i++) {

//         const u32 bd_offset = i * bd_size_bytes;
//         const u32 next_bd_addr =
//             (i == num_descriptors - 1)
//                 ? bd_base_addr
//                 : (bd_base_addr + bd_offset + bd_size_bytes);

//         // NEXT_DESC
//         bd_ptr[(bd_offset + 0x00) / 4] = next_bd_addr;
//         bd_ptr[(bd_offset + 0x04) / 4] = 0;

//         // BUFFER_ADDRESS
//         bd_ptr[(bd_offset + 0x08) / 4] = curr_buf_addr;
//         bd_ptr[(bd_offset + 0x0C) / 4] = 0;

//         // UNUSED / STATUS (cleared)
//         bd_ptr[(bd_offset + 0x10) / 4] = 0;
//         bd_ptr[(bd_offset + 0x14) / 4] = 0;

//         // CONTROL
//         u32 buf_len = pkt_length_bytes;
//         u32 ioc = 0;

//         if (i == last_bd_index) {
//             buf_len = last_bd_bytes;
//             ioc = 1;
//         }

//         bd_ptr[(bd_offset + 0x18) / 4] = buf_len;
//         bd_ptr[(bd_offset + 0x1C) / 4] = ioc;

//         curr_buf_addr += buf_len;
//     }

//     // -------------------------------------------------------------------------
//     // 4. Flush descriptors and buffers
//     // -------------------------------------------------------------------------
//     Xil_DCacheFlushRange(
//         (UINTPTR)bd_base_addr,
//         bd_size_bytes * num_descriptors
//     );

//     Xil_DCacheFlushRange(
//         (UINTPTR)rx_buffer_base,
//         total_bytes
//     );

//     xil_printf(" RX BD chain ready (circular)\r\n");
//     xil_printf(" RX packet size     : %u bytes\r\n", pkt_length_bytes);
//     xil_printf(" RX BD allocated    : %u (power-of-2)\r\n", num_descriptors);
//     xil_printf(" RX BD used         : %u\r\n", bd_used);
//     xil_printf("=== RX BD INIT DONE ===\r\n\r\n");
// }

// /******************************************************************************
//  * Function: init_axi_dma_s2mm
//  * ----------------------------
//  * Initializes the AXI DMA S2MM channel (PL → DDR).
//  *
//  * Assumes:
//  *   - RX BDs already initialized
//  *   - Scatter-Gather enabled in Vivado
//  ******************************************************************************/
// void init_axi_dma_s2mm(u32 dma_base_addr, u32 rx_bd_base_addr)
// {
//     volatile u32 *dma_regs = (u32 *)dma_base_addr;

//     xil_printf("Resetting AXI DMA S2MM...\r\n");

//     // S2MM_DMACR (0x30): Reset
//     dma_regs[0x30 / 4] = 0x4;
//     while (dma_regs[0x30 / 4] & 0x4)
//         ;

//     // S2MM_CURDESC (0x38)
//     dma_regs[0x38 / 4] = rx_bd_base_addr;

//     // Enable S2MM (RS = 1)
//     dma_regs[0x30 / 4] = 0x1;

//     xil_printf("AXI DMA S2MM enabled.\r\n");
// }

// /******************************************************************************
//  * Function: start_and_wait_dma_s2mm
//  * ----------------------------------
//  * Arms the S2MM engine and waits for completion.
//  ******************************************************************************/
// void start_and_wait_dma_s2mm(
//     u32 dma_base_addr,
//     u32 rx_bd_base_addr,
//     unsigned int num_descriptors_exact,
//     unsigned int timeout_limit)
// {
//     volatile u32 *dma_regs = (u32 *)dma_base_addr;

//     const u32 tail_bd_addr =
//         rx_bd_base_addr +
//         BD_SIZE_BYTES * (num_descriptors_exact - 1);

//     xil_printf("Arming S2MM DMA...\r\n");

//     // S2MM_TAILDESC (0x40)
//     dma_regs[0x40 / 4] = tail_bd_addr;

//     unsigned int timeout = 0;

//     while (((dma_regs[0x34 / 4] & 0x2) == 0) &&
//            (timeout < timeout_limit)) {
//         delay_cycles(100000);
//         timeout++;
//     }

//     if (timeout >= timeout_limit) {
//         xil_printf("❌ ERROR: DMA S2MM timeout\r\n");
//     } else {
//         xil_printf("✅ DMA S2MM transfer complete\r\n");
//     }
// }


// /******************************************************************************
//  * Function: init_tx_buffer_descriptors
//  * ------------------------------------
//  * Initializes TX (MM2S) buffer descriptors for streaming init packets
//  * from DDR → PL (init_stream).
//  *
//  * TX direction:
//  *   DDR (INIT_STREAM_DDR_BASE)
//  *      → AXI DMA MM2S
//  *      → HLS init_stream
//  *
//  * Descriptor chain:
//  *   - Circular
//  *   - No IOC required (stream-driven)
//  ******************************************************************************/
// void init_tx_buffer_descriptors(
//     u32 bd_base_addr,
//     u32 tx_buffer_base,
//     unsigned int num_descriptors,
//     unsigned int bd_size_bytes,
//     unsigned int total_bytes,
//     unsigned int pkt_length_bytes)
// {
//     xil_printf("\r\n=== TX BD INITIALIZATION (MM2S) ===\r\n");

//     volatile u32 *bd_ptr = (u32 *)bd_base_addr;

//     // Cache maintenance
//     Xil_DCacheFlushRange(
//         (UINTPTR)tx_buffer_base,
//         total_bytes
//     );

//     Xil_DCacheInvalidateRange(
//         (UINTPTR)bd_base_addr,
//         bd_size_bytes * num_descriptors
//     );

//     u32 curr_buf_addr = tx_buffer_base;

//     for (unsigned int i = 0; i < num_descriptors; i++) {

//         const u32 bd_offset = i * bd_size_bytes;
//         const u32 next_bd_addr =
//             (i == num_descriptors - 1)
//                 ? bd_base_addr
//                 : (bd_base_addr + bd_offset + bd_size_bytes);

//         // NEXT_DESC
//         bd_ptr[(bd_offset + 0x00) / 4] = next_bd_addr;
//         bd_ptr[(bd_offset + 0x04) / 4] = 0;

//         // BUFFER_ADDRESS
//         bd_ptr[(bd_offset + 0x08) / 4] = curr_buf_addr;
//         bd_ptr[(bd_offset + 0x0C) / 4] = 0;

//         // Clear status
//         bd_ptr[(bd_offset + 0x10) / 4] = 0;
//         bd_ptr[(bd_offset + 0x14) / 4] = 0;

//         // CONTROL (bytes to send)
//         bd_ptr[(bd_offset + 0x18) / 4] = pkt_length_bytes;
//         bd_ptr[(bd_offset + 0x1C) / 4] = 0; // no IOC

//         curr_buf_addr += pkt_length_bytes;
//     }

//     Xil_DCacheFlushRange(
//         (UINTPTR)bd_base_addr,
//         bd_size_bytes * num_descriptors
//     );

//     xil_printf(" TX BD chain ready\r\n");
//     xil_printf(" TX packet size  : %u bytes\r\n", pkt_length_bytes);
//     xil_printf(" TX BDs allocated: %u\r\n", num_descriptors);
//     xil_printf("=== TX BD INIT DONE ===\r\n\r\n");
// }



// /******************************************************************************
//  * Function: init_axi_dma_mm2s
//  * ---------------------------
//  * Initializes the AXI DMA MM2S channel (DDR → PL).
//  *
//  * Assumes:
//  *   - TX BDs already initialized
//  *   - Scatter-Gather enabled in Vivado
//  ******************************************************************************/
// void init_axi_dma_mm2s(u32 dma_base_addr, u32 tx_bd_base_addr)
// {
//     volatile u32 *dma_regs = (u32 *)dma_base_addr;

//     xil_printf("Resetting AXI DMA MM2S...\r\n");

//     // MM2S_DMACR (0x00): Reset
//     dma_regs[0x00 / 4] = 0x4;
//     while (dma_regs[0x00 / 4] & 0x4)
//         ;

//     // MM2S_CURDESC (0x08)
//     dma_regs[0x08 / 4] = tx_bd_base_addr;

//     // Enable MM2S (RS = 1)
//     dma_regs[0x00 / 4] = 0x1;

//     xil_printf("AXI DMA MM2S enabled.\r\n");
// }



// /******************************************************************************
//  * Function: start_and_wait_dma_mm2s
//  * --------------------------------
//  * Arms MM2S DMA and waits for completion.
//  ******************************************************************************/
// void start_and_wait_dma_mm2s(
//     u32 dma_base_addr,
//     u32 tx_bd_base_addr,
//     unsigned int num_descriptors_exact,
//     unsigned int timeout_limit)
// {
//     volatile u32 *dma_regs = (u32 *)dma_base_addr;

//     const u32 tail_bd_addr =
//         tx_bd_base_addr +
//         BD_SIZE_BYTES * (num_descriptors_exact - 1);

//     xil_printf("Arming MM2S DMA...\r\n");

//     // MM2S_TAILDESC (0x10)
//     dma_regs[0x10 / 4] = tail_bd_addr;

//     unsigned int timeout = 0;

//     // MM2S_DMASR (0x04), bit[1] = IOC, bit[0] = Halted
//     while (((dma_regs[0x04 / 4] & 0x1) == 0) &&
//            (timeout < timeout_limit)) {
//         delay_cycles(100000);
//         timeout++;
//     }

//     if (timeout >= timeout_limit) {
//         xil_printf("❌ ERROR: DMA MM2S timeout\r\n");
//     } else {
//         xil_printf("✅ DMA MM2S transfer complete\r\n");
//     }
// }
