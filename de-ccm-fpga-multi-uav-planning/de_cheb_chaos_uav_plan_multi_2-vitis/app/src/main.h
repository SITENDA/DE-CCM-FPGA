#ifndef MAIN_H
#define MAIN_H

#include <stdint.h>


#ifdef __aarch64__
#include "xil_mmu.h"
#endif

#if defined(XPAR_UARTNS550_0_BASEADDR)
#include "xuartns550_l.h"       /* to use uartns550 */
#endif

#if (!defined(DEBUG))
extern void xil_printf(const char *format, ...);
#endif

/******************** Constant Definitions **********************************/

/*
 * Device hardware build related constants.
 */
#ifndef SDT

#define DMA_DEV_ID		XPAR_AXIDMA_0_DEVICE_ID

#ifdef XPAR_AXI_7SDDR_0_S_AXI_BASEADDR
#define DDR_BASE_ADDR		XPAR_AXI_7SDDR_0_S_AXI_BASEADDR
#elif defined (XPAR_MIG7SERIES_0_BASEADDR)
#define DDR_BASE_ADDR	XPAR_MIG7SERIES_0_BASEADDR
#elif defined (XPAR_MIG_0_C0_DDR4_MEMORY_MAP_BASEADDR)
#define DDR_BASE_ADDR	XPAR_MIG_0_C0_DDR4_MEMORY_MAP_BASEADDR
#elif defined (XPAR_PSU_DDR_0_S_AXI_BASEADDR)
#define DDR_BASE_ADDR	XPAR_PSU_DDR_0_S_AXI_BASEADDR
#endif

#else

#ifdef XPAR_MEM0_BASEADDRESS
#define DDR_BASE_ADDR		XPAR_MEM0_BASEADDRESS
#endif
#endif

#ifdef XPAR_PSU_DDR_0_BASEADDRESS
#define DDR_BASE_ADDR   XPAR_PSU_DDR_0_BASEADDRESS
#endif

#ifndef DDR_BASE_ADDR
#warning CHECK FOR THE VALID DDR ADDRESS IN XPARAMETERS.H, \
DEFAULT SET TO 0x01000000
#define MEM_BASE_ADDR		0x01000000
#else
#define MEM_BASE_ADDR		(DDR_BASE_ADDR + 0x1000000)
#endif

#define TX_BD_SPACE_BASE	(MEM_BASE_ADDR)
#define TX_BD_SPACE_HIGH	(MEM_BASE_ADDR + 0x00000FFF)
#define RX_BD_SPACE_BASE	(MEM_BASE_ADDR + 0x00001000)
#define RX_BD_SPACE_HIGH	(MEM_BASE_ADDR + 0x00001FFF)
#define TX_BUFFER_BASE		(MEM_BASE_ADDR + 0x00100000)
#define RX_BUFFER_BASE		(MEM_BASE_ADDR + 0x00300000)
#define RX_BUFFER_HIGH		(MEM_BASE_ADDR + 0x004FFFFF)

#define BD_BUF_SIZE         4096

#define POLL_TIMEOUT_COUNTER	    1000000000U

#define STREAM_WORD_BYTES           16      // 128 bits
// #define MAX_PKT_LEN              16      // one 128-bit word
// #define WORDS_PER_PKT            1       // 1 beat per packet
/* Or if sending N 128-bit words:
#define MAX_PKT_LEN                 (N * 16)
#define WORDS_PER_PKT               N

Nothing special here — just ensure:
packet_length_bytes = WORDS_PER_PKT * 16;

*/

#define MARK_UNCACHEABLE            0x701

#define TEST_START_VALUE	        0xC

/* On Zynq UltraScale+ MPSoC (AXU3EG), timer frequency ≈ 33.333 MHz */
/* Timer and performance counter functions */
#define CPU_TIMER_FREQUENCY         33333000.0   // ~33.333 MHz

/* ============================================================================
 * 2. PROBLEM / ALGORITHM PARAMETERS
 *    (Must match HLS compile-time constants)
 * ========================================================================== */
#define MAX_DIMENSIONS              128
#define MAX_POPULATION              128
#define MAX_POP_SIZE                MAX_POPULATION
#define MAX_POINTS_PER_DIM          32
#define MAX_POLYGONS                200
#define MAX_VERTICES_PER_POLYGON   	50
#define MAX_VERTICES        		MAX_POLYGONS * MAX_VERTICES_PER_POLYGON
#define MAX_SAMPLES                 2048

#define MAX_RAW_POINTS              (MAX_DIMENSIONS * MAX_POINTS_PER_DIM)

#define POPULATION_SIZE             128
#define RUN_ID                      10

#define MAX_GENERATIONS             1024
#define NUM_GENERATIONS             MAX_GENERATIONS
#define MAX_SEEDS					MAX_POP_SIZE
#define NUM_SEEDS					MAX_SEEDS

#define BETA_MIN                    0.2f
#define BETA_MAX                    0.8f
#define PCR_VALUE                   0.2f

#define PADDING_AT_BOUNDARY         50

// #define NUM_DIMENSIONS              128
// #define NUM_ROWS                    NUM_DIMENSIONS
#define MAX_WAYPOINTS_PER_DIM          32

#define CORNER_OFFSET               5.0  // 5 meters

#define HLS_IP_BASE_ADDR            XPAR_DE_CHEB_CHAOS_UAV_PL_1_BASEADDR

// ======================================================
// Maximum Data Sizes
// ======================================================

#define MAX_WAYPOINTS               4096    // 32 * 128
#define MAX_CHAOS_VALUES            1000

#define CHAOS_STRUCT_BYTES           sizeof(ChaosSequenceStruct_PS)

#define MAX_WAYPOINTS_BYTES          (MAX_WAYPOINTS * WAYPOINT_STRUCT_BYTES)      // 64 KB
#define MAX_CHAOS_BYTES              (MAX_CHAOS_VALUES * CHAOS_STRUCT_BYTES)      // 16 KB

#define MAX_INIT_STREAM_BYTES        (MAX_WAYPOINTS_BYTES + MAX_CHAOS_BYTES)      // ~80 KB

// ======================================================
// DDR Memory Layout
// ======================================================

// Use TX buffer region as INIT stream source for DMA
#define INIT_STREAM_DDR_BASE            TX_BUFFER_BASE

// Place raw waypoint load buffer AFTER INIT stream region
#define WAYPOINTS_DDR_BASE              (INIT_STREAM_DDR_BASE + 0x00020000)  // +128KB

// Safety limit for file load
#define MAX_WAYPOINTS_FILE_SIZE_BYTES   MAX_WAYPOINTS_BYTES

#define MAX_OBSTACLES_FILE_SIZE_BYTES   (8 * 1024 * 1024)  // example 8MB
#define OBSTACLES_DDR_BASE              0x20000000  // your chosen DDR address
#define DIMENSION_POINTS_DDR_BASE       0x21000000

#define MAX_ELEMENTS (128 * 16384)       // 2,097,152
#define MAX_FILE_SIZE (16 * 1024 * 1024) // 16 MB
#define CHUNK_SIZE 131072                // 128 KB per read

#define SD1_BASE_ADDR 0xFF170000U
#define SD1_CLK_CTRL 0xFF5E0060U   // CRL_APB->SDIO1_REF_CTRL
#define SD1_RESET_CTRL 0xFF5E0224U // RST_FPD_SDIO1_RESET_CTRL

#define CSV_LINE_MAX 512

#define MAX_OBS_PRINT 5

/* --------------------------------------------------------------------------
 * Replace previous ChaoticSeqDDR definition with an in-process buffer.
 * This places the buffer in the program's writable RAM (which is DDR).
 * -------------------------------------------------------------------------- */
#define MAX_CHAOS_FILE_SIZE_BYTES (16U * 1024U * 1024U) // 16 MB

#define ChaoticSeqDDR ((double *)chaotic_ddr_buf)

/**************************** Type Definitions *******************************/
typedef struct {
    uint64_t lo;
    uint64_t hi;
} __attribute__((aligned(16))) u128_word;

typedef struct {
    uint32_t geom_id;            // Added to map range to specific geometry
    uint32_t start_vertex_index; // Index in the global PolygonVertex array
    uint32_t vertex_count;       // Number of vertices for this polygon
    double   min_x;              // Added for bounding box optimization
    double   max_x;              // Added for bounding box optimization
    double   min_y;              // Added for bounding box optimization
    double   max_y;              // Added for bounding box optimization
} PolygonRange;

typedef struct {
    double x;
    double y;
    uint32_t dimension_id;
    uint32_t row_id;
    uint32_t local_id;
    uint32_t forward_connectivity;
    uint8_t connectivity_192bit[24];
} Waypoint;

typedef struct {
    uint32_t start_index;
    uint32_t count;
} DimensionInfo;

typedef struct {
    uint32_t dimension_id;
    uint32_t count;
    Waypoint points[MAX_POINTS_PER_DIM];
} DimensionPoints;

typedef struct {
    uint32_t geom_id;
    uint8_t  geom_type;
    uint32_t vertex_id;
    double   x;
    double   y;
} PolygonVertex;

typedef struct {
    double x;
    double y;
    uint32_t parent_geom_id;
    uint32_t vertex_id;
} CornerWaypoint;

typedef struct {
    double min;      // lower bound of slice
    double max;      // upper bound of slice
    uint32_t index;  // slice index
} AxisSlice;

// ---------------------------------------------------------
// PS Waypoint: Matches ap_uint<128> Waypoint in PL
// ---------------------------------------------------------
typedef struct {
    uint16_t x_q12_4;                   // [15  - 0]
    uint16_t y_q12_4;                   // [31  - 16]
    uint8_t  dimension_id;              // [39  - 32]
    uint8_t  local_id;                  // [47  - 40]
    uint32_t forward_connectivity;      // [79  - 48]
    uint32_t backward_connectivity;     // [111 - 80]
    uint16_t padding;                   // [119 - 112]
    uint16_t tag;                       // [127 - 120]
    double x_double;                   
    double y_double;
} __attribute__((packed)) PS_Waypoint;

// ---------------------------------------------------------
// PS Dimension: Matches ap_uint<128> Dimension in PL
// ---------------------------------------------------------
typedef struct {
    uint8_t  dimension_id;   // [7   - 0]
    float    min_val;        // [39  - 8]  - Note: PS float is 32-bit
    float    max_val;        // [71  - 40] - Note: PS float is 32-bit
    uint8_t  num_waypoints;  // [79  - 72]
    uint16_t free_ratio;     // [95  - 80]
    uint32_t reserved;       // [127 - 96]
} __attribute__((packed)) PS_Dimension;

#endif  //  MAIN_H