#include "PackData.h"

int PackData(u32 time_seed, unsigned int num_dimensions, 
             uint32_t* total_init_words, uint32_t* total_init_bytes)
{
    // Reset the counter at the start of packing
    *total_init_words = 0;
    u128_word *init_stream_ptr = (u128_word *)INIT_STREAM_DDR_BASE;

    // ============================================================
    // A. Append Chebyshev Chaos (128-bit words)
    // ============================================================
    xil_printf("[2] Generating Chebyshev chaos -> INIT stream...\r\n");

    ChaosSequenceStruct_PS *chaos_ptr = (ChaosSequenceStruct_PS *)(init_stream_ptr + *total_init_words);

    if (LoadChebyshevSequence_To_InitStream(
            chaos_ptr,
            MAX_GENERATIONS,
            time_seed,
            0.0) != XST_SUCCESS)
    {
        xil_printf("❌ Chaos generation failed.\r\n");
        return XST_FAILURE;
    }
    *total_init_words += MAX_GENERATIONS;
    xil_printf("   Chaos words: %u\r\n", MAX_GENERATIONS);

    // ============================================================
    // B. Append Dimensions
    // ============================================================
    xil_printf("Packing Dimensions (Meta + Bounds)...\r\n");

    for (unsigned int i = 0; i < num_dimensions; i++) {
        uint8_t actual_count = g_pl_dimensions[i].num_waypoints;
        uint16_t dim_meta = (uint16_t)((i & 0xFF) | ((actual_count & 0xFF) << 8));

        u128_word dim_pkt;
        dim_pkt.lo = 0;
        dim_pkt.hi = 0;

        dim_pkt.lo |= (uint64_t)dim_meta;                   // Bits 0-15
        dim_pkt.hi |= ((uint64_t)TAG_DIMENSIONS_IN << 60);  //  // Bits 124-127 (Tag)
        init_stream_ptr[*total_init_words] = dim_pkt;
        (*total_init_words)++;
    }
    xil_printf("Added %d dimensions to INIT stream.\r\n", num_dimensions);

    // ============================================================
    // C. Waypoints (Streaming the 32xN grid)
    // ============================================================
    xil_printf("[D] Packing Waypoints (4 packets per waypoint)...\r\n");

    uint32_t total_wpts_to_send = 0;

    for (uint32_t d = 0; d < num_dimensions; d++) {
        total_wpts_to_send += g_pl_dimensions[d].num_waypoints;
    }
    
    // Call specialized packer
    PackWaypointsToStream_ByDimension(
        g_pl_dimensions,
        g_pl_waypoints,
        num_dimensions,
        init_stream_ptr,
        total_init_words
    );

    xil_printf("✅ Added %u VALID Waypoints (%u AXI words)...\r\n", total_wpts_to_send, total_wpts_to_send * 4);

    // ============================================================
    // D. Append Seeds (Generation followed by Population)
    // ============================================================
    xil_printf("[E] Packing Seeds into INIT stream...\r\n");

    // 1. Generation Seeds
    for (uint32_t i = 0; i < MAX_GENERATIONS; i++) {
        u128_word *word = &init_stream_ptr[*total_init_words];
        word->lo = (uint64_t)rand();
        word->hi = ((uint64_t)TAG_GEN_SEED_IN << 60);
        (*total_init_words)++;
    }

    // 2. Population Seeds
    for (uint32_t i = 0; i < MAX_POPULATION; i++) {
        u128_word *word = &init_stream_ptr[*total_init_words];
        word->lo = (uint64_t)rand();
        word->hi = ((uint64_t)TAG_POP_SEED_IN << 60);
        (*total_init_words)++;
    }

    // ============================================================
    // E. Finalize and Flush
    // ============================================================
    *total_init_bytes = (*total_init_words) * 16; // 128-bit = 16 bytes

    // Update HLS register
    Xil_Out32(HLS_IP_BASE_ADDR + UAV_DE_ADDR_WORDS_PER_PKT, *total_init_words);

    // Flush cache
    Xil_DCacheFlushRange((INTPTR)INIT_STREAM_DDR_BASE, *total_init_bytes);

    xil_printf("===============================================\r\n");
    xil_printf(" ✅ INIT Stream Ready for DMA\r\n");
    xil_printf("   Total init words : %u\r\n", *total_init_words);
    xil_printf("   Total init bytes : %u\r\n", *total_init_bytes);
    xil_printf("===============================================\r\n");

    return XST_SUCCESS;   
}



void PackWaypointsToStream_ByDimension(
    PS_Dimension *dims,
    PS_Waypoint *wpts,
    uint32_t num_dims,
    u128_word *init_stream_ptr,
    uint32_t *total_words)
{
    for (uint32_t d = 0; d < num_dims; d++)
    {
        uint32_t count = dims[d].num_waypoints;

        for (uint32_t p = 0; p < count; p++)
        {
            uint32_t idx = (d * MAX_POINTS_PER_DIM) + p;
            PS_Waypoint *wp = &wpts[idx];

            uint8_t fwd_indices[20];
            uint8_t bwd_indices[20];
            uint8_t fwd_count, bwd_count;

            MaskToIndices(wp->forward_connectivity, fwd_indices, &fwd_count);
            MaskToIndices(wp->backward_connectivity, bwd_indices, &bwd_count);

            // ================= PACKET 1 =================
            u128_word *p1 = &init_stream_ptr[(*total_words)++];
            p1->lo = 0; p1->hi = 0;

            p1->lo |= (uint64_t)fwd_count;
            p1->lo |= (uint64_t)bwd_count << 8;

            uint32_t coords = (uint32_t)((wp->x_q12_4 & 0xFFFF) | ((wp->y_q12_4 & 0xFFFF) << 16));
            p1->lo |= (uint64_t)coords << 16;

            p1->lo |= (*(uint64_t*)&fwd_indices[0] & 0xFFFF) << 48;
            p1->hi |= (*(uint64_t*)&fwd_indices[2] & 0x0FFFFFFFFFFFFFFFULL);

            p1->hi |= ((uint64_t)TAG_WAYPOINT_PKT_1_IN << 60);

            // ================= PACKET 2 =================
            u128_word *p2 = &init_stream_ptr[(*total_words)++];
            p2->lo = 0; p2->hi = 0;

            p2->lo |= (*(uint64_t*)&fwd_indices[9] >> 4) | (*(uint64_t*)&fwd_indices[17] << 60);
            p2->hi |= (*(uint32_t*)&fwd_indices[17] >> 4) & 0xFFFFF;
            p2->hi |= (*(uint64_t*)&bwd_indices[0] & 0xFFFFFFFFFFULL) << 20;

            p2->hi |= ((uint64_t)TAG_WAYPOINT_PKT_2_IN << 60);

            // ================= PACKET 3 =================
            u128_word *p3 = &init_stream_ptr[(*total_words)++];
            p3->lo = 0; p3->hi = 0;

            p3->lo |= (*(uint64_t*)&bwd_indices[5]);
            p3->hi |= (*(uint64_t*)&bwd_indices[13] & 0x00FFFFFFFFFFFFFFULL);

            p3->hi |= ((uint64_t)TAG_WAYPOINT_PKT_3_IN << 60);

            // ================= PACKET 4 =================
            u128_word *p4 = &init_stream_ptr[(*total_words)++];
            p4->lo = 0; p4->hi = 0;

            p4->lo |= (uint64_t)(wp->forward_connectivity);
            p4->lo |= (uint64_t)(wp->backward_connectivity) << 32;

            p4->hi |= ((uint64_t)TAG_WAYPOINT_PKT_4_IN << 60);
        }
    }
}

// // Main Packing Loop
// void PackWaypointsToStream(PS_Waypoint *g_pl_waypoints, uint32_t total_wpts, u128_word *init_stream_ptr, uint32_t *total_words) {
    
//     for (uint32_t i = 0; i < total_wpts; i++) {
//         PS_Waypoint *wp = &g_pl_waypoints[i];
        
//         uint8_t fwd_indices[20]; // 160 bits
//         uint8_t bwd_indices[20]; // 160 bits
//         uint8_t fwd_count, bwd_count;

//         // Convert bitmasks to index lists
//         MaskToIndices(wp->forward_connectivity, fwd_indices, &fwd_count);
//         MaskToIndices(wp->backward_connectivity, bwd_indices, &bwd_count);

//         // --- PACKET 1: Meta(16), Coords(32), FwdPart1(76), Tag(4) ---
//         u128_word *p1 = &init_stream_ptr[(*total_words)++];
//         p1->lo = 0; p1->hi = 0;
        
//         // Bits 0-7: fwd_count, 8-15: bwd_count
//         p1->lo |= (uint64_t)fwd_count;
//         p1->lo |= (uint64_t)bwd_count << 8;
//         // Bits 16-47: Coords
//         uint32_t coords = (uint32_t)((wp->x_q12_4 & 0xFFFF) | ((wp->y_q12_4 & 0xFFFF) << 16));
//         p1->lo |= (uint64_t)coords << 16;
//         // Bits 48-63: Fwd Indices [15:0]
//         p1->lo |= (*(uint64_t*)&fwd_indices[0] & 0xFFFF) << 48;
//         // Bits 64-123: Fwd Indices [75:16] (60 bits)
//         p1->hi |= (*(uint64_t*)&fwd_indices[2] & 0x0FFFFFFFFFFFFFFFULL);
//         // Bits 124-127: Tag
//         p1->hi |= ((uint64_t)TAG_WAYPOINT_PKT_1_IN << 60);

//         // --- PACKET 2: FwdPart2(84), BackPart1(40), Tag(4) ---
//         u128_word *p2 = &init_stream_ptr[(*total_words)++];
//         p2->lo = 0; p2->hi = 0;
        
//         // Bits 0-63: Fwd Indices [139:76]
//         p2->lo |= (*(uint64_t*)&fwd_indices[9] >> 4) | (*(uint64_t*)&fwd_indices[17] << 60);
//         // Bits 64-83: Fwd Indices [159:140] (Remaining 20 bits)
//         p2->hi |= (*(uint32_t*)&fwd_indices[17] >> 4) & 0xFFFFF;
//         // Bits 84-123: Back Indices [39:0] (40 bits)
//         p2->hi |= (*(uint64_t*)&bwd_indices[0] & 0xFFFFFFFFFFULL) << 20;
//         // Bits 124-127: Tag
//         p2->hi |= ((uint64_t)TAG_WAYPOINT_PKT_2_IN << 60);

//         // --- PACKET 3: BackPart2(120), Unused(4), Tag(4) ---
//         u128_word *p3 = &init_stream_ptr[(*total_words)++];
//         p3->lo = 0; p3->hi = 0;
        
//         // Bits 0-63: Back Indices [103:40]
//         p3->lo |= (*(uint64_t*)&bwd_indices[5]);
//         // Bits 64-119: Back Indices [159:104] (56 bits)
//         p3->hi |= (*(uint64_t*)&bwd_indices[13] & 0x00FFFFFFFFFFFFFFULL);
//         // Bits 124-127: Tag
//         p3->hi |= ((uint64_t)TAG_WAYPOINT_PKT_3_IN << 60);

//         // --- PACKET 4: Forward Mask (32) + Backward Mask (32) + Tag(4) ---
//         u128_word *p4 = &init_stream_ptr[(*total_words)++];
//         p4->lo = 0; 
//         p4->hi = 0;

//         // Bits 0–31: Forward mask
//         p4->lo |= (uint64_t)(wp->forward_connectivity);

//         // Bits 32–63: Backward mask
//         p4->lo |= (uint64_t)(wp->backward_connectivity) << 32;

//         // Bits 124–127: Tag
//         p4->hi |= ((uint64_t)TAG_WAYPOINT_PKT_4_IN << 60);
        
//     }
// }

// Helper to convert a 32-bit mask into a dense 160-bit index structure
// (32 possible slots * 5 bits per index = 160 bits)
void MaskToIndices(uint32_t mask, uint8_t *indices_160bit, uint8_t *count_out) {
    uint8_t count = 0;
    // Clear the 20-byte (160-bit) buffer
    for(int b=0; b<20; b++) indices_160bit[b] = 0;

    for (int j = 0; j < 32; j++) {
        if (mask & (1U << j)) {
            // Calculate bit offset for this 5-bit index
            uint32_t bit_offset = count * 5;
            uint32_t byte_idx = bit_offset / 8;
            uint32_t bit_in_byte = bit_offset % 8;

            // Pack 5 bits of 'j' into the byte array
            // This handles indices spanning across byte boundaries
            uint32_t val = (uint32_t)j << bit_in_byte;
            indices_160bit[byte_idx]   |= (uint8_t)(val & 0xFF);
            indices_160bit[byte_idx+1] |= (uint8_t)((val >> 8) & 0xFF);
            
            count++;
        }
    }
    *count_out = count;
}
