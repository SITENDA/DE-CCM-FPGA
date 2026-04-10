// // =============================================================================
// // dma_config.h
// // =============================================================================
// #ifndef DMA_CONFIG_H
// #define DMA_CONFIG_H

// #include <xil_types.h>
// #include <xil_printf.h>
// #include <xil_cache.h>

// /* ============================================================================
//  * 1. GLOBAL BASE ADDRESSES (Vivado Address Map)
//  * ========================================================================== */
// #define DDR_BASE_ADDR           XPAR_PSU_DDR_0_BASEADDRESS
// #define DMA_BASE_ADDR           XPAR_AXI_DMA_0_BASEADDR
// #define HLS_IP_BASE_ADDR        XPAR_DE_CHEB_CHAOS_UAV_0_BASEADDR

// /* Scratch DDR region used exclusively by this application */
// #define DDR_SCRATCH_BASE        (DDR_BASE_ADDR + 0x01000000)

// /* ============================================================================
//  * 2. PROBLEM / ALGORITHM PARAMETERS
//  *    (Must match HLS compile-time constants)
//  * ========================================================================== */
// #define NUM_DIMENSIONS          30
// #define MAX_DIMENSIONS          127
// #define MAX_POINTS_PER_DIM      127
// #define MAX_RAW_POINTS          (MAX_DIMENSIONS * MAX_POINTS_PER_DIM)

// #define POPULATION_SIZE         30
// #define MAX_GENERATIONS         1000
// #define NUM_GENERATIONS         1000

// #define BETA_MIN                0.2f
// #define BETA_MAX                0.8f
// #define PCR_VALUE               0.2f

// /* ============================================================================
//  * 3. WAYPOINT DATA FORMAT (WPTS.BIN)
//  * ========================================================================== */
// /*
//  * Each waypoint is a PackedSearchPoint:
//  *   - 128 bits (16 bytes)
//  *   - Matches Python + HLS bit packing
//  */
// #define WAYPOINT_STRUCT_SIZE    16  /* bytes */
// #define MAX_WAYPOINTS           MAX_RAW_POINTS

// #define MAX_WAYPOINTS_FILE_SIZE_BYTES \
//     (MAX_WAYPOINTS * WAYPOINT_STRUCT_SIZE)

// /* DDR staging buffer for raw WPTS.BIN */
// #define WAYPOINTS_DDR_BASE      (DDR_SCRATCH_BASE + 0x00000000)

// /* ============================================================================
//  * 4. CHAOS SEQUENCE (Chebyshev Map)
//  * ========================================================================== */
// /*
//  * Chaos sequence:
//  *   - Generated on PS
//  *   - Written via DMA MM2S
//  *   - Loaded into chaos_seq BRAM in PL
//  */
// #define CHAOS_SEQ_LENGTH        MAX_GENERATIONS
// #define CHAOS_SEQ_ELEM_SIZE     sizeof(double)
// #define CHAOS_SEQ_TOTAL_BYTES  (CHAOS_SEQ_LENGTH * CHAOS_SEQ_ELEM_SIZE)

// /* DDR staging buffer for chaos sequence DMA */
// #define CHAOS_SEQ_DDR_BASE      (WAYPOINTS_DDR_BASE + MAX_WAYPOINTS_FILE_SIZE_BYTES + 0x10000)

// /* ============================================================================
//  * 5. DMA INIT STREAM (MM2S → PL)
//  * ========================================================================== */
// /*
//  * Init stream carries InitWord packets:
//  *   { sel[2:0], addr[31:3], data[63:32] }
//  *
//  * Used for:
//  *   - coords_x
//  *   - coords_y
//  *   - connectivity
//  *   - meta_data
//  *   - wp_lookup
//  *   - chaos_seq
//  */
// #define INIT_PKT_WORD_BYTES     sizeof(u64)

// /* Conservative upper bound for init packets */
// #define MAX_INIT_PKTS           ( \
//     (2 * MAX_RAW_POINTS) +     /* coords_x + coords_y */ \
//     (2 * MAX_RAW_POINTS) +     /* connectivity + meta */ \
//     (MAX_RAW_POINTS)   +       /* wp_lookup */ \
//     (CHAOS_SEQ_LENGTH)         /* chaos sequence */ \
// )

// /* DDR buffer used by DMA MM2S */
// #define INIT_STREAM_DDR_BASE    (CHAOS_SEQ_DDR_BASE + CHAOS_SEQ_TOTAL_BYTES + 0x10000)
// #define INIT_STREAM_MAX_BYTES  (MAX_INIT_PKTS * INIT_PKT_WORD_BYTES)

// /* ============================================================================
//  * 6. DMA OUTPUT STREAM (PL → S2MM)
//  * ========================================================================== */
// /*
//  * Output stream (64-bit words):
//  *   - AXI-lite debug header
//  *   - Waypoint echo/debug
//  *   - Optimization results
//  */
// #define AXILITE_DEBUG_WORDS     14
// #define WAYPOINT_DEBUG_WORDS    (4 + 6 * MAX_WAYPOINTS)

// #define TOTAL_OUTPUT_WORDS      (AXILITE_DEBUG_WORDS + WAYPOINT_DEBUG_WORDS)
// #define OUTPUT_WORD_BYTES       sizeof(u64)

// // #define WORDS_PER_PKT           256
// #define PKT_BYTES               (WORDS_PER_PKT * OUTPUT_WORD_BYTES)

// #define TOTAL_OUTPUT_BYTES      (TOTAL_OUTPUT_WORDS * OUTPUT_WORD_BYTES)

// /* DDR buffer for DMA S2MM */
// #define OUTPUT_STREAM_DDR_BASE  (INIT_STREAM_DDR_BASE + INIT_STREAM_MAX_BYTES + 0x20000)

// /* ============================================================================
//  * 7. DMA SCATTER-GATHER DESCRIPTOR LAYOUT
//  * ========================================================================== */
// #define BD_SIZE_BYTES           0x40  /* 64 bytes */

// #define BD_NUM_EXACT \
//     ((TOTAL_OUTPUT_WORDS + WORDS_PER_PKT - 1) / WORDS_PER_PKT)

// #define CEIL_POWER_OF_2(n)      \
// ({                              \
//     unsigned int __n = (n);     \
//     __n--;                      \
//     __n |= __n >> 1;            \
//     __n |= __n >> 2;            \
//     __n |= __n >> 4;            \
//     __n |= __n >> 8;            \
//     __n |= __n >> 16;           \
//     __n++;                      \
//     __n;                        \
// })

// #define BD_NUM                 CEIL_POWER_OF_2(BD_NUM_EXACT)
// #define BD_REGION_BYTES        (BD_NUM * BD_SIZE_BYTES)

// /* Descriptor region (RX = S2MM) */
// #define RX_BD_BASE             (DDR_SCRATCH_BASE + 0x00800000)
// #define RX_BUFFER_BASE         (RX_BD_BASE + BD_REGION_BYTES + 0x2000)

// /* ============================================================================
//  * 8. MISC
//  * ========================================================================== */
// #define DMA_TIMEOUT_LIMIT      10000
// #define TLAST_FLAG             (1U << 28)
// #define BD_BYTES_MASK          0x007FFFFFU

// /* BD layout offsets used when writing BDs earlier in
//  * init_rx_buffer_descriptors: 0x00 : NEXT pointer (word) 0x04 : reserved 0x08 :
//  * buffer addr low 0x0C : buffer addr hi/reserved 0x10 : reserved 0x14 :
//  * reserved 0x18 : buffer length (word) 0x1C : status / control (word)   <--
//  * typical place for status
//  *
//  * If your BD structure uses a different offset for status, update
//  * BD_STATUS_OFFSET.
//  */
// #define BD_STATUS_OFFSET        0x1C

// /* ============================================================================
//  * 9. DMA HELPER PROTOTYPES
//  * ========================================================================== */
// void init_rx_buffer_descriptors(
//     u32 bd_base_addr,
//     u32 rx_buffer_base,
//     unsigned int num_descriptors,
//     unsigned int bd_size_bytes,
//     unsigned int total_bytes,
//     unsigned int pkt_length_bytes
// );

// void init_axi_dma_s2mm(u32 dma_base_addr, u32 rx_bd_base_addr);
// void delay_cycles(volatile int count);

// void init_tx_buffer_descriptors(
//     u32 bd_base_addr,
//     u32 tx_buffer_base,
//     unsigned int num_descriptors,
//     unsigned int bd_size_bytes,
//     unsigned int total_bytes,
//     unsigned int pkt_length_bytes);

// void init_axi_dma_mm2s(u32 dma_base_addr, u32 tx_bd_base_addr);

// void start_and_wait_dma_mm2s(
//     u32 dma_base_addr,
//     u32 tx_bd_base_addr,
//     unsigned int num_descriptors_exact,
//     unsigned int timeout_limit);

// #endif /* DMA_CONFIG_H */
