//  data_receiver_functions.c

#include "data_receiver_functions.h"
#include "uav_de_ip_regs.h"
#include <sys/_intsup.h>


void receive_data_from_rx(unsigned int num_dimensions, unsigned int population_size)
{
    XAxiDma_BdRing *TxRingPtr;
    XAxiDma_Bd *BdPtr;
    int ProcessedBdCount;

    TxRingPtr = XAxiDma_GetTxRing(&AxiDma);

    int TimeOut = POLL_TIMEOUT_COUNTER;

    while (TimeOut) {

        ProcessedBdCount = XAxiDma_BdRingFromHw(TxRingPtr, XAXIDMA_ALL_BDS, &BdPtr);
        
        if (ProcessedBdCount > 0) {
                xil_printf("TX BD processed: %d\r\n", ProcessedBdCount);
                /* Free processed BDs */
                XAxiDma_BdRingFree(TxRingPtr, ProcessedBdCount, BdPtr);
                break;
        }
        TimeOut--;
    }

    // --------------------------------------------------
    // TX polling complete
    // --------------------------------------------------

    if (TimeOut == 0) { 
        xil_printf("TX timeout!\r\n"); 
    }
    else { 
        xil_printf("TX done.\r\n"); 
    }

    // --------------------------------------------------
    // NOW begin RX polling (Correct SG version)
    // --------------------------------------------------

    XAxiDma_BdRing *RxRingPtr;
    XAxiDma_Bd *RxBdPtr;
    int RxProcessedBdCount;
    RxRingPtr = XAxiDma_GetRxRing(&AxiDma);
    TimeOut = POLL_TIMEOUT_COUNTER;
    int received = 0;
    bool done = false;

    xil_printf("Starting RX Polling...\r\n");

    while (!done && TimeOut > 0) {
        RxProcessedBdCount = XAxiDma_BdRingFromHw(RxRingPtr, XAXIDMA_ALL_BDS, &RxBdPtr);

        // Inside your while(!done && TimeOut > 0) loop in main.c

        if (RxProcessedBdCount > 0) {
            XAxiDma_Bd *BdCur = RxBdPtr;
            
            for (int i = 0; i < RxProcessedBdCount; i++) {
                // Find out exactly how much the DMA actually wrote into this specific BD
                u32 actual_len = XAxiDma_BdGetActualLength(BdCur, RxRingPtr->MaxTransferLen);
                UINTPTR buf_addr = XAxiDma_BdGetBufAddr(BdCur);
                
                // Maintenance: Sync CPU cache with DDR
                Xil_DCacheInvalidateRange(buf_addr, actual_len);
                
                // CALL: We process 1 BD at a time. 
                // We pass the actual length received so the decoder doesn't read garbage.
                if(process_sent_data((u64 *)buf_addr, 1, actual_len, num_dimensions, population_size)) {
                    done = true; 
                }

                BdCur = (XAxiDma_Bd *)XAxiDma_BdRingNext(RxRingPtr, BdCur);
            }

            // Free processed BDs
            XAxiDma_BdRingFree(RxRingPtr, RxProcessedBdCount, RxBdPtr);
            
            // REFILL CALL: 
            // Pass the base/high addresses and the 4096 constant
            RefillRxRing(RxRingPtr, RX_BUFFER_BASE, RX_BUFFER_HIGH, 4096);
            
            received = 1;
            TimeOut = POLL_TIMEOUT_COUNTER; 
        }
        TimeOut--;
    }

    if (!received) { xil_printf("RX timeout!\r\n"); }
    bool ap_ctrl = Xil_In32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_AP_CTRL);
    xil_printf("AP Ctrl value %d.\r\n", ap_ctrl);

}



bool process_sent_data(u64 * rx_buffer_base_addr,
                       int RxProcessedBdCount,
                       int max_packet_length,
                       unsigned int num_dimensions, int population_size)
{
    u64 *rx_data = rx_buffer_base_addr;
    int total_words = (max_packet_length * RxProcessedBdCount) / 8;
    bool end_streaming = false;

    u64 packed_buffer[10];
    int packed_idx = 0;
    bool collecting = false;
    u16 current_gen = 0;

    for (int i = 0; i < total_words; i++)
    {
        u64 raw = rx_data[i];
        if (raw == 0) {

        }
        // DO NOT skip zero — zero is valid packed data

        u8 tag = (u8)((raw >> 56) & 0xFF);

        // =====================================================
        // 🔥 PRIORITY: HANDLE PACKED DATA FIRST
        // =====================================================
        if (collecting)
        {
            if (tag == TAG_DEBUG_GEN_END)
            {
                decode_packed_individual(packed_buffer, current_gen, num_dimensions);
                // xil_printf("GEN %u END, ", current_gen);
                // xil_printf(".");

                collecting = false;
            }
            else
            {
                if (packed_idx < 10)
                {
                    packed_buffer[packed_idx++] = raw;
                }
            }

            continue; // 🚨 CRITICAL: skip switch
        }

        const char* tag_name = get_tag_name(tag);

        switch (tag)
        {
            case TAG_PADDING:
                xil_printf(".");
                end_streaming = true;
                break;

            case TAG_CLEAR_STREAM:
                break;

            case TAG_DEBUG_AXILITE_SIGNAL_START:
            case TAG_DEBUG_AXILITE_SIGNAL_END:
                xil_printf("\r\n--- %s ---\r\n", tag_name);
                break;
                xil_printf("\r\n--- %s ---\r\n", tag_name);
                break;
            case TAG_DEBUG_BEST_START:
            case TAG_DEBUG_BEST_END:
                // xil_printf(".");
                break;

            case TAG_DEBUG_GEN_START:
            {
                collecting = true;
                packed_idx = 0;

                memset(packed_buffer, 0, sizeof(packed_buffer));  // ✅ ADD THIS

                current_gen = (u16)((raw >> 46) & 0x3FF);

                // xil_printf("GEN %u START...", current_gen);
                // xil_printf(".");
                break;
            }

            case TAG_BEST_INDIVIDUAL_COST:
            {
                union { u32 i; float f; } conv;
                conv.i = (u32)(raw & 0xFFFFFFFF);
                float fitness = conv.f;

                // Use current_gen (updated in START tag) instead of last_gen_id
                log_generation_to_file(
                    current_gen,      // Use the gen ID we just parsed
                    last_genes,       // The genes decoded at GEN_END
                    num_dimensions,   // Use the parameter passed to the function
                    fitness,
                    population_size
                );
                break;
            }

            // -------- FLOAT / PARAM PACKETS --------
            case TAG_START_X_FINAL:
            case TAG_START_Y_FINAL:
            case TAG_TARGET_X_FINAL:
            case TAG_TARGET_Y_FINAL:
            case TAG_BETA_MIN:
            case TAG_BETA_MAX:
            case TAG_PCR:
            case TAG_NUM_WAYPOINTS:
            case TAG_NUM_DIMENSIONS:
            case TAG_NUM_GENERATIONS:
            case TAG_POPULATION_SIZE:
            case TAG_MAX_POINTS_PER_DIM:
            case TAG_NUM_GEN_SEEDS:
            case TAG_NUM_POP_SEEDS:
            case TAG_WORDS_PER_PKT:
            case TAG_NUM_WP_LOADED:
            case TAG_NUM_CHAOS_LOADED:
            case TAG_NUM_DIMENSIONS_LOADED:
            case TAG_NUM_GEN_SEEDS_LOADED:
            case TAG_NUM_POP_SEEDS_LOADED:
                decode_single_float_packet(raw, tag);
                break;

            default:
                // Ignore unknowns safely (no more spam)
                break;
        }

        if (end_streaming) break;
    }

    return end_streaming;
}



/**
 * RefillRxRing: Submits free BDs to Hardware with a circular buffer strategy.
 * * @param RxRingPtr: Pointer to the DMA RX channel ring
 * @param BufferBase: Start of the RX DDR memory region
 * @param BufferHigh: End of the RX DDR memory region
 * @param BdBufSize: Size allocated for each BD (e.g., 4096)
 */
/**
 * Submits free BDs to Hardware using a circular buffer strategy.
 */
int RefillRxRing(XAxiDma_BdRing *RxRingPtr, UINTPTR BufferBase, UINTPTR BufferHigh, u32 BdBufSize)
{
    int Status;
    int FreeBdCount;
    XAxiDma_Bd *BdPtr;
    XAxiDma_Bd *BdCurPtr;
    
    // Internal state to track where the next BD should point in DDR
    static UINTPTR CurrentWriteHead = 0;

    // First-run initialization
    if (CurrentWriteHead == 0) {
        CurrentWriteHead = BufferBase;
    }

    FreeBdCount = XAxiDma_BdRingGetFreeCnt(RxRingPtr);
    if (FreeBdCount == 0) return XST_SUCCESS;

    // Reserve BDs in the software ring
    Status = XAxiDma_BdRingAlloc(RxRingPtr, FreeBdCount, &BdPtr);
    if (Status != XST_SUCCESS) return XST_FAILURE;

    BdCurPtr = BdPtr;
    for (int Index = 0; Index < FreeBdCount; Index++) {

        // Point this BD to the current head of our circular DDR buffer
        Status = XAxiDma_BdSetBufAddr(BdCurPtr, CurrentWriteHead);
        if (Status != XST_SUCCESS) return XST_FAILURE;

        // Tell DMA it can write up to BdBufSize (4096) bytes here
        Status = XAxiDma_BdSetLength(BdCurPtr, BdBufSize, RxRingPtr->MaxTransferLen);
        if (Status != XST_SUCCESS) return XST_FAILURE;

        // Reset control bits (Hardware handles SOP/EOP for RX)
        XAxiDma_BdSetCtrl(BdCurPtr, 0);

        // Advance the write head for the next descriptor
        CurrentWriteHead += BdBufSize;

        // Wrap around if we hit the end of the designated RX region
        if (CurrentWriteHead + BdBufSize > BufferHigh) {
            CurrentWriteHead = BufferBase;
        }

        BdCurPtr = (XAxiDma_Bd *)XAxiDma_BdRingNext(RxRingPtr, BdCurPtr);
    }

    // Hand the BDs over to the AXI DMA engine
    return XAxiDma_BdRingToHw(RxRingPtr, FreeBdCount, BdPtr);
}


