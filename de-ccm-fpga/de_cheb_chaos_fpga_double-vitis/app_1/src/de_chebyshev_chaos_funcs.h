/******************************************************************************
 * File: de_chebyshev_chaos_funcs.h
 * Description:
 *   Header for all functions to be used in the main implementation of the DE
 *   Chebyshev Chaotic algorithm. DE Chebyshev Chaos HLS IP stream receiver (AXI
 *   DMA SG).
 *   System configuration header for the DE Chebyshev Chaos Stage 1 test.
 *   Defines memory addresses, streaming parameters, control registers,
 *   and debug structures shared between main() and DMA utilities.
 *
 * Author: Amos — Oct 2025
 ******************************************************************************/
#ifndef DE_CHEBYSHEV_CHAOS_H
#define DE_CHEBYSHEV_CHAOS_H

#include "xaxidma.h"
#include "xaxidma_hw.h"
#include "xil_cache.h"
#include "xil_printf.h"
#include "xil_types.h"
#include "xparameters.h"
#include "xsdps.h"
#include <ff.h>
#include "packet_definitions.h"
#include "xde_cheb_chaos_fpga_hw.h"
#include "chebyshev_chaos_generator.h"
// -----------------------------------------------------------------------------
// Base Addresses (From Vivado Address Map)
// -----------------------------------------------------------------------------
#define DDR_BASE_ADDR XPAR_PSU_DDR_0_BASEADDRESS
#define MEM_BASE_ADDR (DDR_BASE_ADDR + 0x01000000)
#define DMA_BASE_ADDR XPAR_AXI_DMA_0_BASEADDR
#define HLS_IP_BASE_ADDR XPAR_DE_CHEB_CHAOS_FPGA_1_BASEADDR

// --- Fundamental streaming parameters (set once) ---
#define NUM_DIMENSIONS       30U
#define POPULATION_SIZE      20U
#define MAX_GENERATIONS      1000U   // including gen-0 best cost (+ maybe others)

static const long long COST_SCALE = 100000000000000LL; // 1e14

// How many words each function emits:
// - best_cost per generation  -> MAX_GENERATIONS words (gen0..genN-1)
// - optionally you stream initial population? add INIT_POP_WORDS if used
// - best_vector words         -> NUM_DIMENSIONS
// - final cost                -> 1
// Adjust if your IP emits more (trial costs, etc.)
#define WORDS_PER_FUNCTION ( (MAX_GENERATIONS) + (NUM_DIMENSIONS) + 1U )

#define NUMBER_OF_COST_FUNCTIONS 8U


#define BETA_MIN 0.2f
#define BETA_MAX 0.8f
#define PCR_VALUE 0.2f

// -----------------------------------------------------------------------------
// DMA Scatter-Gather Memory Layout (aligned and expanded for 64 packets)
// -----------------------------------------------------------------------------

// //
// -----------------------------------------------------------------------------
// // Simplified Streaming Parameters (for chaos + population + cost streaming)
// //
// -----------------------------------------------------------------------------
// // The simplified HLS kernel streams:
// //  (1) chaos_seq[1024] values
// //  (2) population_size × num_dimensions (40 × 30 = 1200) population values
// //  (3) population_size (40) cost values
// //  (4) final best cost (1 value)

// #define PARENT_WORDS (POPULATION_SIZE * 1) // 40
#define PARENT_BEST_COST_WORD                                                  \
  (1) // This is implicitly part of BEST_COST_WORDS in the code, but kept for
      // calculation consistency

#define MAX_GEN_RUN                                                            \
  (MAX_GENERATIONS) // 10000 generations (1 is initial, 999 in the loop)

// #define CHAOS_WORDS (MAX_GEN_RUN) // 1023
// #define GENES_OUTPUT_COUNT (4)    // Generations 1, 2, 3, 4
// #define MUTANT_GENE_WORDS \
//   (GENES_OUTPUT_COUNT * POPULATION_SIZE * NUM_DIMENSIONS) // 4 * 40 * 30 =
//   4800
// #define TRIAL_GENE_WORDS \
//   (GENES_OUTPUT_COUNT * POPULATION_SIZE * NUM_DIMENSIONS) // 4 * 40 * 30 =
//   4800
// #define TRIAL_COST_WORDS (MAX_GEN_RUN * POPULATION_SIZE)  // 1023 * 40 =
// 40920
#define BEST_COST_WORDS (MAX_GEN_RUN) // 1023
#define MEAN_COST_WORDS (MAX_GEN_RUN) // 1023
#define STD_COST_WORDS (MAX_GEN_RUN)  // 1023

#define BEST_VECTOR_WORDS (NUM_DIMENSIONS) // 30
#define GLOBAL_BEST_WORD (1)               // TAG_FINAL_COST


// TOTAL_WORDS in 64-bit words (must match IP stream exactly)
#define TOTAL_WORDS ( WORDS_PER_FUNCTION * (NUMBER_OF_COST_FUNCTIONS) )

// words per DMA packet (choose power-of-two or multiple of cache lines if you like)
#define WORDS_PER_PKT 256U   // you can reduce to 128/64 if BD count balloons

#define TOTAL_BYTES (TOTAL_WORDS * U64_BYTES)
#define PKT_LENGTH (WORDS_PER_PKT * U64_BYTES)

#define DMA_RUN_OFFSET (TOTAL_BYTES + 0x20000) // +128 KB safety padding

// In de_chebyshev_chaos_funcs.h (add these after TOTAL_BYTES)

// ============================================================================
// 🧮 DMA Buffer Descriptor and Buffer Space Calculations (Robust Version)
// ============================================================================

// BD descriptor constants
#define BD_SIZE 0x40U
#define BD_REGION_SIZE (BD_NUM * BD_SIZE)

#define U64_BYTES sizeof(u64)

// exact number of packets needed
#define BD_NUM_EXACT ((TOTAL_WORDS + WORDS_PER_PKT - 1U) / WORDS_PER_PKT)

// small safety pad for BD count to avoid corner cases
#define BD_SAFETY_PAD 2U


// align BD count to next power of two for SG engine stability
#define CEIL_POWER_OF_2(n) ({ unsigned int __n = (n); __n--; __n |= __n >> 1; __n |= __n >> 2; __n |= __n >> 4; __n |= __n >> 8; __n |= __n >> 16; __n++; __n; })

#define BD_NUM_PADDED (BD_NUM_EXACT + BD_SAFETY_PAD)

#define BD_NUM CEIL_POWER_OF_2(BD_NUM_PADDED)

// RX buffer region base (use MEM_BASE_ADDR)
#define RX_BD_SPACE_BASE (MEM_BASE_ADDR + 0x0001000U)
#define RX_BUFF_BASE (RX_BD_SPACE_BASE + BD_REGION_SIZE + 0x2000U)

#define MAX_FILE_SIZE (16 * 1024 * 1024) // 16 MB
#define CHUNK_SIZE 131072                // 128 KB per read

#define TIMEOUT_LIMIT 10000 // Extended DMA timeout

#define DEBUG_SAMPLE_RATE 8

#define GEN_NONE 32767

#define ALLOWED_SIZE (0x40000000U - 0x01000000U)

/* On Zynq UltraScale+ MPSoC (AXU3EG), timer frequency ≈ 33.333 MHz */
/* Timer and performance counter functions */
#define CPU_TIMER_FREQUENCY 33333000.0   // ~33.333 MHz


/* BD status bit that indicates TLAST was seen for this BD.
 * Commonly observed at bit 28 in Xilinx SG BD status word.
 * If your platform differs, inspect BD status prints below and change this.
 */
#define TLAST_FLAG (1U << 28)

/* Mask for bytes transferred (lower 23 bits is common) */
#define BD_BYTES_MASK 0x007FFFFFU /* keep the low 23 bits (adjust if needed)   \
                                   */

// Define offsets as per your HLS synthesis report (example offsets)
#define HLS_CTRL_ADDR_NUM_DIMENSIONS                                           \
  XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_NUM_DIMENSIONS_DATA
#define HLS_CTRL_ADDR_POPULATION_SIZE                                          \
  XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_POPULATION_SIZE_DATA
#define HLS_CTRL_ADDR_MAX_GENERATIONS                                          \
  XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_MAX_GENERATIONS_DATA
#define HLS_CTRL_ADDR_BETA_MIN                                                 \
  XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_BETA_MIN_DATA
#define HLS_CTRL_ADDR_BETA_MAX                                                 \
  XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_BETA_MAX_DATA
#define HLS_CTRL_ADDR_PCR XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_PCR_DATA
#define HLS_CTRL_ADDR_AP_CTRL XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_AP_CTRL
#define HLS_CTRL_ADDR_WORDS_PER_PKT                                            \
  XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_WORDS_PER_PKT_DATA
#define HLS_CTRL_ADDR_FUNC_TYPE                                                \
  XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_FUNC_TYPE_DATA
#define HLS_CTRL_ADDR_ISR XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_ISR
// add this mapping for the number_of_runs control register
#define HLS_CTRL_ADDR_NUMBER_OF_RUNS                                           \
  XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_NUMBER_OF_RUNS_DATA
#define HLS_CTRL_ADDR_RUN_SEED_DATA                                            \
  XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_RUN_SEED_DATA
#define HLS_CTRL_ADDR_FUNC_ID_DATA XDE_CHEB_CHAOS_FPGA_CTRL_BUS_ADDR_FUNC_ID_DATA

// DMA Register Offsets
#define S2MM_DMASR_OFFSET XAXIDMA_SR_OFFSET // S2MM DMA Status
#define S2MM_DMACR_OFFSET XAXIDMA_CR_OFFSET // S2MM DMA Control
#define IOC_IRQ_BIT (1 << 0)
#define DLY_IRQ_BIT (1 << 1)
#define ERR_IRQ_BIT (1 << 2)

// -----------------------------------------------------------------------------
// HLS IP Control Register Map (auto-generated from Vitis HLS)
// -----------------------------------------------------------------------------
#define HLS_CTRL_ADDR_FLOATS_PER_PKT 0x10
#define HLS_CTRL_ADDR_NUM_PACKETS 0x18

#define CHAOS_INIT 0.75f

#define NUM_HOST_RUNS 10

// Safe default: allowed DDR window for BD + Rx buffers (adjust for your board)
#ifndef ALLOWED_DDR_WINDOW_BYTES
#define ALLOWED_DDR_WINDOW_BYTES (0x02000000U) // 32 MB by default - adjust if needed
#endif


#define FLOAT_TO_U32(x)                                                        \
  ({                                                                           \
    union {                                                                    \
      float f;                                                                 \
      u32 i;                                                                   \
    } _tmp;                                                                    \
    _tmp.f = (x);                                                              \
    _tmp.i;                                                                    \
  })
#define U32_TO_FLOAT(x)                                                        \
  ({                                                                           \
    union {                                                                    \
      float f;                                                                 \
      u32 i;                                                                   \
    } _tmp;                                                                    \
    _tmp.i = (x);                                                              \
    _tmp.f;                                                                    \
  })

#define IS_COST_TAG(t) ( \
    (t == TAG_BEST_COST_SPHERE) || \
    (t == TAG_BEST_COST_SCHWEFEL_1_2) || \
    (t == TAG_BEST_COST_SCHWEFEL_2_21) || \
    (t == TAG_BEST_COST_SCHWEFEL_2_22) || \
    (t == TAG_BEST_COST_ROSENBROCK) || \
    (t == TAG_BEST_COST_DIXON_PRICE) || \
    (t == TAG_BEST_COST_RASTRIGIN) || \
    (t == TAG_BEST_COST_ACKLEY) || \
    (t == TAG_FINAL_COST_SPHERE) || \
    (t == TAG_FINAL_COST_SCHWEFEL_1_2) || \
    (t == TAG_FINAL_COST_SCHWEFEL_2_21) || \
    (t == TAG_FINAL_COST_SCHWEFEL_2_22) || \
    (t == TAG_FINAL_COST_ROSENBROCK) || \
    (t == TAG_FINAL_COST_DIXON_PRICE) || \
    (t == TAG_FINAL_COST_RASTRIGIN) || \
    (t == TAG_FINAL_COST_ACKLEY) )

/* --------------------------------------------------------------------------
 * Utility: CPU cycle counter
 * -------------------------------------------------------------------------- */
static inline uint64_t read_cpu_counter(void) {
  uint64_t cnt;
  asm volatile("mrs %0, cntvct_el0" : "=r"(cnt));
  return cnt;
}

static inline u32 get_time_seed() {
  uint64_t cnt;
  asm volatile("mrs %0, cntvct_el0" : "=r"(cnt)); // Read 64-bit virtual counter
  return (u32)cnt;                                // Use lower 32 bits
}

/* --------------------------------------------------------------------------
 * Function Prototypes
 * -------------------------------------------------------------------------- */
void ListFilesOnSD(const TCHAR *path);
int FfsSdPolledExample(FIL *file, FATFS *fatfs, u8 *SourceAddress,
                       u8 *DestinationAddress, char *TestFileName,
                       char *SD_File);

int LoadChaoticSequence_BRAM(FIL *file, FATFS *fatfs,
                             const char *chaotic_filename, BYTE *buffer,
                             uint32_t chunk_size, uint32_t max_file_size_bytes);


void print_double_as_int(double val);
void print_float(const char *label, float val);
void print_float_high_precision(const char *label, double val);
void print_value_14(const char *label, double v);
uint64_t measure_ip_execution_cycles(u32 hls_ip_base_addr);
const char* tag_to_str(enum DebugTag tag);

// -----------------------------------------------------------------------------
// Function Declarations
// -----------------------------------------------------------------------------

void delay_cycles(volatile int count);
const char* get_cost_function_name(unsigned int func_id);

void init_rx_buffer_descriptors(u32 bd_base_addr, u32 rx_buffer_base,
                                unsigned int num_descriptors,
                                unsigned int bd_size_bytes,
                                unsigned int total_bytes,
                                unsigned int pkt_length_bytes);

void init_axi_dma_s2mm(u32 dma_base_addr, u32 rx_bd_base_addr);
static void dma_clear_and_run(u32 dma_base_addr);
double compute_T0_equivalent();

void start_and_wait_dma_s2mm(u32 dma_base_addr, u32 hls_ip_base_addr,
                             u32 hls_ap_ctrl_offset, u32 rx_bd_base_addr,
                             unsigned int bd_size_bytes,
                             unsigned int num_descriptors,
                             unsigned int timeout_limit);

void read_and_decode_dma_stream(u32 dma_base_addr, u32 rx_buff_base,
                                unsigned int total_bytes,
                                unsigned int words_per_pkt,
                                unsigned int num_packets);

void read_and_decode_dma_stream_csv(u32 dma_base_addr, u32 rx_buff_base,
                                    unsigned int total_bytes,
                                    unsigned int total_words,
                                    unsigned int words_per_pkt,
                                    unsigned int num_packets);
int LoadChebyshevSequence_To_BRAM(double *ddr_buf,
                                  uint32_t max_iter,
                                  uint32_t seed,
                                  double init_x);
// new (added num_runs)
void configure_and_start_de_chebyshev_chaos_1025(
    u32 hls_ip_base_addr, u32 num_dimensions, u32 population_size,
    u32 max_generations, u32 words_per_pkt, u32 run_seed, u32 func_id, float beta_min, float beta_max,
    float pCR);

void print_float_6(const char *label, float val);

// -----------------------------------------------------------------------------
// Debug and Tag Handling
// -----------------------------------------------------------------------------

float u2f(u32 x);
void print_debug_packet(const DebugPacket *p);
DebugPacket decode_packet(u64 raw);

void generate_and_write_chaos_sequence(float *base_addr, int max_generations);
void initialize_population(float *parent_pop_base_addr, int population_size,
                           int num_dimensions, float min_val, float max_val,
                           int use_host_pop, int func_id, int run_id,
                           float *lb_bram_base, float *ub_bram_base,
                           int use_host_bounds);
void initialize_bounds(float *lb_base, float *ub_base, int num_dimensions,
                       float lb_val, float ub_val, int use_host_bounds,
                       int func_id, int run_id);
void read_trial_population(float *base_addr, float *host_buffer,
                           int population_size, int num_dimensions);
float cost_function(const float *vec, int offset, int nd);
void compute_trial_costs(float *trial_pop, float *trial_cost,
                         int population_size, int num_dimensions);
void write_costs_to_fpga(float *trial_cost_base, float *parent_cost_base,
                         float *trial_cost, float *parent_cost,
                         int population_size);
void trigger_fpga_next_generation(u32 hls_ip_base_addr);
void compute_initial_parent_costs(float *parent_pop_base_addr,
                                  float *parent_cost_base_addr,
                                  int population_size, int num_dimensions,
                                  float (*cost_func)(const float *, int));
float sphere_cost(const float *x, int nd);

int init_sd_card(XSdPs *SdInstance);

void check_ip_completion_polling(void);

void check_dma_s2mm_interrupt(u32 dma_base_addr);

void check_ip_done_flag_polling(u32 hls_ip_base_addr, u32 timeout_limit);

static void print_raw64_hex(u64 w);

// const char* func_to_string(enum CostFunction f);

#endif //   DE_CHEBYSHEV_CHAOS_H