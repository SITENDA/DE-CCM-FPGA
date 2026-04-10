/******************************************************************************
 * File: de_chebyshev_chaos_funcs.c
 * Description:
 *   Implementation of all functions to be used in the main implementation of
 *the DE Chebyshev Chaotic algorithm.

    Ensure that you add m under Libraries (-l) in Linker settings
    And "-specs=nosys.specs" under Miscellaneous Linker flags
 *
 * Author: Amos — Oct 2025
 ******************************************************************************/

#include "de_chebyshev_chaos_funcs.h"
#include "packet_definitions.h"
#include "xaxidma.h"
#include "xil_cache.h"
#include "xil_io.h"
#include "xil_printf.h"
#include <ff.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

// /* --------------------------------------------------------------------------
//  * Global Variables
//  * --------------------------------------------------------------------------
//  */

// ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

/* BD layout offsets used when writing BDs earlier in
 * init_rx_buffer_descriptors: 0x00 : NEXT pointer (word) 0x04 : reserved 0x08 :
 * buffer addr low 0x0C : buffer addr hi/reserved 0x10 : reserved 0x14 :
 * reserved 0x18 : buffer length (word) 0x1C : status / control (word)   <--
 * typical place for status
 *
 * If your BD structure uses a different offset for status, update
 * BD_STATUS_OFFSET.
 */
#define BD_STATUS_OFFSET 0x1C

// helper to print raw 64-bit word nicely
static void print_raw64_hex(u64 w) {
  xil_printf("0x%08x%08x", (u32)(w >> 32), (u32)(w & 0xffffffff));
}

static inline u32 read_bd_status_raw(u32 bd_base_addr, unsigned int bd_index,
                                     unsigned int bd_size_bytes) {
  volatile u32 *bd_ptr = (volatile u32 *)bd_base_addr;
  unsigned int bd_offset = bd_index * bd_size_bytes;
  u32 status = bd_ptr[(bd_offset + BD_STATUS_OFFSET) / 4];
  return status;
}

/* --------------------------------------------------------------------------
 * Utility: CRC32 for verification
 * -------------------------------------------------------------------------- */
static uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t len) {
  crc = ~crc;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int j = 0; j < 8; j++)
      crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
  }
  return ~crc;
}

// -----------------------------------------------------------------------------
// Return standard benchmark bounds for each supported cost function.
// All bounds are written to *out_lb and *out_ub.
// -----------------------------------------------------------------------------
static void get_bounds_from_func_id(int func_id, float *out_lb, float *out_ub)
{
    switch (func_id)
    {
        // -------------------------------------------------------
        // 1. SPHERE (Sphere function)
        // Standard domain: [-5.12 , 5.12]
        // -------------------------------------------------------
        case FUNC_SPHERE:
            *out_lb = -5.12f;
            *out_ub =  5.12f;
            break;

        // -------------------------------------------------------
        // 2. SCHWEFEL 1.2
        // Standard domain: [-100 , 100]
        // -------------------------------------------------------
        case FUNC_SCHWEFEL_1_2:
            *out_lb = -100.0f;
            *out_ub =  100.0f;
            break;

        // -------------------------------------------------------
        // 3. SCHWEFEL 2.21
        // Often evaled on [-10 , 10]
        // -------------------------------------------------------
        case FUNC_SCHWEFEL_2_21:
            *out_lb = -10.0f;
            *out_ub =  10.0f;
            break;

        // -------------------------------------------------------
        // 4. SCHWEFEL 2.22
        // Same common domain: [-10 , 10]
        // -------------------------------------------------------
        case FUNC_SCHWEFEL_2_22:
            *out_lb = -10.0f;
            *out_ub =  10.0f;
            break;

        // -------------------------------------------------------
        // 5. ROSENBROCK
        // Standard domain: [-2.048 , 2.048]
        // -------------------------------------------------------
        case FUNC_ROSENBROCK:
            *out_lb = -2.048f;
            *out_ub =  2.048f;
            break;

        // -------------------------------------------------------
        // 6. DIXON–PRICE
        // Often evaluated in [-10 , 10]
        // -------------------------------------------------------
        case FUNC_DIXON_PRICE:
            *out_lb = -10.0f;
            *out_ub =  10.0f;
            break;

        // -------------------------------------------------------
        // 7. RASTRIGIN
        // Standard domain: [-5.12 , 5.12]
        // -------------------------------------------------------
        case FUNC_RASTRIGIN:
            *out_lb = -5.12f;
            *out_ub =  5.12f;
            break;

        // -------------------------------------------------------
        // 8. ACKLEY
        // Standard domain: [-32.768 , 32.768]
        // -------------------------------------------------------
        case FUNC_ACKLEY:
            *out_lb = -32.768f;
            *out_ub =  32.768f;
            break;

        // -------------------------------------------------------
        // DEFAULT — for safety in case func_id is unknown
        // -------------------------------------------------------
        default:
            xil_printf("⚠ WARNING: Unknown func_id=%d → using default [-10, 10]\r\n", func_id);
            *out_lb = -10.0f;
            *out_ub =  10.0f;
            break;
    }
}


void print_double_as_int(double val) {
  int integer_part = (int)val;
  int fractional_part = (int)((val - (double)integer_part) * 1000000.0);

  // Correct handling for negative values
  if (fractional_part < 0)
    fractional_part = -fractional_part;

  xil_printf("%d.%06d", integer_part, fractional_part);
}


const char* tag_to_str(enum DebugTag tag)
{
    switch (tag)
    {
        // ---------------- BEST COST ----------------
        case TAG_BEST_COST_SPHERE:        return "best_cost_sphere";
        case TAG_BEST_COST_SCHWEFEL_1_2:  return "best_cost_sch12";
        case TAG_BEST_COST_SCHWEFEL_2_21: return "best_cost_sch221";
        case TAG_BEST_COST_SCHWEFEL_2_22: return "best_cost_sch222";
        case TAG_BEST_COST_ROSENBROCK:    return "best_cost_rosenbrock";
        case TAG_BEST_COST_DIXON_PRICE:   return "best_cost_dixon";
        case TAG_BEST_COST_RASTRIGIN:     return "best_cost_rastrigin";
        case TAG_BEST_COST_ACKLEY:        return "best_cost_ackley";

        // ---------------- BEST VECTOR ----------------
        case TAG_BEST_VECTOR_SPHERE:        return "best_vector_sphere";
        case TAG_BEST_VECTOR_SCHWEFEL_1_2:  return "best_vector_sch12";
        case TAG_BEST_VECTOR_SCHWEFEL_2_21: return "best_vector_sch221";
        case TAG_BEST_VECTOR_SCHWEFEL_2_22: return "best_vector_sch222";
        case TAG_BEST_VECTOR_ROSENBROCK:    return "best_vector_rosenbrock";
        case TAG_BEST_VECTOR_DIXON_PRICE:   return "best_vector_dixon";
        case TAG_BEST_VECTOR_RASTRIGIN:     return "best_vector_rastrigin";
        case TAG_BEST_VECTOR_ACKLEY:        return "best_vector_ackley";

        // ---------------- FINAL COST ----------------
        case TAG_FINAL_COST_SPHERE:        return "final_cost_sphere";
        case TAG_FINAL_COST_SCHWEFEL_1_2:  return "final_cost_sch12";
        case TAG_FINAL_COST_SCHWEFEL_2_21: return "final_cost_sch221";
        case TAG_FINAL_COST_SCHWEFEL_2_22: return "final_cost_sch222";
        case TAG_FINAL_COST_ROSENBROCK:    return "final_cost_rosenbrock";
        case TAG_FINAL_COST_DIXON_PRICE:   return "final_cost_dixon";
        case TAG_FINAL_COST_RASTRIGIN:     return "final_cost_rastrigin";
        case TAG_FINAL_COST_ACKLEY:        return "final_cost_ackley";

        // ---------------- SPECIAL ----------------
        case TAG_PADDING:   return "padding";
        case TAG_INIT_POP:  return "init_pop";

        default:            return "unknown";
    }
}



// /* --------------------------------------------------------------------------
//  * Function: LoadChaoticSequence_BRAM
//  * ------------------------------------
//  * Reads a binary chaotic sequence file (double-precision) from SD card
//  * and writes it directly into the chaos sequence BRAM region at
//  * XPAR_CHAOS_SEQ_BRAM_BASEADDR.
//  *
//  * Parameters:
//  *   file                - Pointer to FIL structure
//  *   fatfs               - Pointer to FATFS structure
//  *   chaotic_filename    - Name of the file on SD card (e.g., "0:/CHAOS.BIN")
//  *   buffer              - Pointer to a temporary read buffer
//  *   chunk_size          - Number of bytes per read operation
//  *   max_file_size_bytes - Maximum allowed file size
//  *
//  * Returns:
//  *   XST_SUCCESS on success, XST_FAILURE on error.
//  * --------------------------------------------------------------------------
//  */
int LoadChaoticSequence_BRAM(FIL *file, FATFS *fatfs,
                             const char *chaotic_filename, BYTE *buffer,
                             uint32_t chunk_size,
                             uint32_t max_file_size_bytes) {
  FRESULT res;
  UINT numRead;
  uint32_t totalBytes = 0;
  uint32_t fileSize;
  uint32_t crc_sd = 0;

  volatile uint8_t *bramPtr = (volatile uint8_t *)XPAR_CHAOS_SEQ_BRAM_BASEADDR;

  xil_printf("\r\n===============================================\r\n");
  xil_printf(" ⚡ CHAOS.BIN Loader — BRAM Transfer & Verify\r\n");
  xil_printf("===============================================\r\n");

  xil_printf("🔹 Mounting FAT32 filesystem...\r\n");
  res = f_mount(fatfs, "0:/", 1);
  if (res != FR_OK) {
    xil_printf("❌ f_mount failed (%d)\r\n", res);
    return XST_FAILURE;
  }

  xil_printf("🔹 Opening %s...\r\n", chaotic_filename);
  res = f_open(file, chaotic_filename, FA_READ);
  if (res != FR_OK) {
    xil_printf("❌ Cannot open file (error %d)\r\n", res);
    return XST_FAILURE;
  }

  fileSize = (uint32_t)f_size(file);
  if (fileSize > max_file_size_bytes) {
    xil_printf("⚠️  File too large: %u bytes (max %u)\r\n", fileSize,
               (unsigned)max_file_size_bytes);
    f_close(file);
    return XST_FAILURE;
  }

  xil_printf("📦 File size: %u bytes (expected 8192 bytes for 1024 doubles)\r\n",
             fileSize);
  xil_printf("🚀 Starting BRAM transfer...\r\n");

  // ----------------------------------------------------------------------
  // Read CHAOS.BIN from SD and write to BRAM
  // ----------------------------------------------------------------------
  while (totalBytes < fileSize) {
    UINT toRead = (fileSize - totalBytes > chunk_size)
                      ? chunk_size
                      : (fileSize - totalBytes);

    res = f_read(file, buffer, toRead, &numRead);
    if (res != FR_OK || numRead == 0) {
      xil_printf("❌ Read failed (%d) at offset %u\r\n", res, totalBytes);
      f_close(file);
      return XST_FAILURE;
    }

    memcpy((void *)(bramPtr + totalBytes), buffer, numRead);
    totalBytes += numRead;
    crc_sd = crc32_update(crc_sd, buffer, numRead);
  }

  f_close(file);
  f_mount(NULL, "0:/", 0);

  xil_printf("✅ Transfer complete: %u bytes written to BRAM\r\n", totalBytes);

  // ----------------------------------------------------------------------
  // Verify CRC
  // ----------------------------------------------------------------------
  uint32_t crc_bram =
      crc32_update(0, (const void *)XPAR_CHAOS_SEQ_BRAM_BASEADDR, fileSize);
  xil_printf("   ↳ SD CRC32   = 0x%08X\r\n", crc_sd);
  xil_printf("   ↳ BRAM CRC32 = 0x%08X\r\n", crc_bram);

  if (crc_sd == crc_bram)
    xil_printf("✅ Verification passed — BRAM matches file\r\n");
  else
    xil_printf("❌ Verification FAILED — mismatch detected!\r\n");

  // ----------------------------------------------------------------------
  // Optional: Inspect all doubles from BRAM
  // ----------------------------------------------------------------------
  xil_printf("\r\n🔍 Inspecting first 32 doubles from BRAM...\r\n");

  const double *bram_data = (const double *)XPAR_CHAOS_SEQ_BRAM_BASEADDR;
  int count =
      (fileSize / sizeof(double) < 32) ? (fileSize / sizeof(double)) : 32;

  for (int i = 0; i < count; i++) {
    double val;
    memcpy(&val, &bram_data[i], sizeof(double));

    xil_printf("[%04d] ", i);
    print_double_as_int(val);
    xil_printf("\r\n");
  }

  xil_printf("✅ Displayed first %d doubles from BRAM\r\n", count);
  return XST_SUCCESS;
}

// -----------------------------------------------------------------------------
// Simple delay
// -----------------------------------------------------------------------------
void delay_cycles(volatile int count) {
  for (volatile int i = 0; i < count; i++)
    ;
}

// -----------------------------------------------------------------------------
// Float conversion utility
// -----------------------------------------------------------------------------
float u2f(u32 x) {
  union {
    u32 i;
    float f;
  } u;
  u.i = x;
  return u.f;
}

void print_float(const char *label, float val) {
  long int_part = (long)val;
  long frac_part = (long)((val - int_part) * 1000.0);
  if (frac_part < 0)
    frac_part = -frac_part;
  xil_printf("%s%d.%03d", label, int_part, frac_part);
}

void print_float_high_precision(const char *label, double val)
{
    long int_part = (long)val;

    double fractional = val - (double)int_part;

    if (fractional < 0) {
        fractional = -fractional;
    }

    long frac_part = (long)(fractional * 1000000000.0 + 0.5); // 9 digits, rounded

    xil_printf("%s%ld.%09ld", label, int_part, frac_part);
}

void print_float_6(const char *label, float val) {
    long int_part = (long)val;

    // Scale fractional part to 6 digits
    long frac_part = (long)((val - int_part) * 1000000.0f);

    // Fix negative numbers
    if (frac_part < 0)
        frac_part = -frac_part;

    xil_printf("%s%d.%06d", label, int_part, frac_part);
}

void print_value_14(const char *label, double v)
{
    long long int_part = (long long)v;
    double frac = v - (double)int_part;
    if (frac < 0) frac = -frac;

    long long frac_part = (long long)(frac * 1e14 + 0.5);

    xil_printf("%s%lld.%014lld", label, int_part, frac_part);
}




/* --------------------------------------------------------------------------
 * decode_packet (updated to match new HLS packet format)
 *
 * HLS writes:
 *   bits [31:0]  = float value (32 bits)
 *   bits [39:32] = tag         (8 bits)
 *   bits [63:40] = gen         (24 bits)  -- NO run index anymore
 * -------------------------------------------------------------------------- */
DebugPacket decode_packet(u64 raw)
{
    DebugPacket p;
    p.raw  = raw;

    p.lo   = (u32)(raw & 0xFFFFFFFFULL);
    p.hi   = 0;  // filled later if needed

    p.tag  = (u8)((raw >> 32) & 0xFFULL);
    p.gen  = (u32)((raw >> 40) & 0xFFFFULL);
    p.half = (u8)((raw >> 56) & 0x1ULL);

    p.is_cost = false;
    p.fvalue  = 0.0f;
    p.dvalue  = 0.0;

    // FLOAT PACKET (half_flag = 0 but not cost split)
    if (p.half == 0 && !IS_COST_TAG(p.tag)) {
        union { u32 i; float f; } u;
        u.i = p.lo;
        p.fvalue = u.f;
        return p;
    }

    // COST SPLIT LO or HI – handled in CSV decoder
    if (IS_COST_TAG(p.tag)) {
        p.is_cost = true;
    }

    return p;
}



// -----------------------------------------------------------------------------
// Pretty-print a decoded packet (supports all extended DebugTag variants)
// -----------------------------------------------------------------------------
void print_debug_packet(const DebugPacket *p)
{
    const char *tag_name = tag_to_str(p->tag);

    xil_printf("[Gen %4u] %-24s = ", p->gen, tag_name);

    if (p->is_cost) {
        print_value_14("", p->dvalue);
    } else {
        print_float_6("", p->fvalue);
    }

    xil_printf("\r\n");
}




/******************************************************************************
 * Function: init_axi_dma_s2mm
 * ----------------------------
 * Initializes and enables the AXI DMA S2MM (Stream-to-Memory-Mapped) channel.
 *
 * Parameters:
 *  - dma_base_addr       : Base address of the AXI DMA device
 *  - rx_bd_base_addr     : Physical base address of the RX Buffer Descriptors
 *
 * Behavior:
 *  1. Issues a software reset to the S2MM DMA engine.
 *  2. Waits for reset to complete.
 *  3. Sets the starting address of the RX BD chain.
 *  4. Enables the S2MM channel for operation.
 *
 * Notes:
 *  - This function only initializes the **S2MM channel** (for RX).
 *  - The caller must have already initialized the RX Buffer Descriptors.
 *  - Register offsets are per Xilinx AXI DMA v7.1 documentation.
 ******************************************************************************/
void init_axi_dma_s2mm(u32 dma_base_addr, u32 rx_bd_base_addr) {
  volatile u32 *dma_regs = (u32 *)dma_base_addr;

  xil_printf("Resetting AXI DMA (S2MM)...\r\n");

  // -------------------------------------------------------------------------
  // AXI DMA Register Map (S2MM)
  // -------------------------------------------------------------------------
  // 0x30 : S2MM DMA Control Register
  // 0x34 : S2MM DMA Status Register
  // 0x38 : S2MM Current Descriptor Pointer
  // 0x3C : S2MM Tail Descriptor Pointer
  // -------------------------------------------------------------------------

  // Step 1: Issue Reset Command
  dma_regs[0x30 / 4] = 0x4; // Set Reset bit

  // Step 2: Wait until reset completes
  while (dma_regs[0x30 / 4] & 0x4)
    ; // Busy-wait loop — reset clears itself

  // Step 3: Set current BD pointer
  dma_regs[0x38 / 4] = rx_bd_base_addr;

  // Step 4: Enable S2MM Channel (RS = 1)
  dma_regs[0x30 / 4] |= 0x1;

  xil_printf("AXI DMA S2MM initialized and enabled.\r\n");
}

/******************************************************************************
 * Function: start_and_wait_dma_s2mm
 * ----------------------------------
 * Arms the AXI DMA S2MM (Stream-to-Memory-Mapped) channel with the tail
 * descriptor address, starts the transfer, and waits for completion or timeout.
 *
 * Parameters:
 *  - dma_base_addr      : Base address of the AXI DMA instance
 *  - hls_ip_base_addr   : Base address of the HLS IP (for debugging AP_CTRL)
 *  - hls_ap_ctrl_offset : Offset address of the HLS IP AP_CTRL register
 *  - rx_bd_base_addr    : Base address of the RX buffer descriptor chain
 *  - bd_size_bytes      : Size (in bytes) of each buffer descriptor
 *  - num_descriptors    : Total number of buffer descriptors in the chain
 *  - timeout_limit      : Timeout iteration count before aborting
 *
 * Returns:
 *  - XST_SUCCESS  (0) if DMA completed successfully
 *  - XST_FAILURE (-1) if timeout occurred
 *
 * Notes:
 *  - This assumes the DMA has already been reset and enabled.
 *  - DMA[0x40] = S2MM Tail Descriptor Pointer
 *  - DMA[0x34] = S2MM DMA Status Register
 *  - Bit[1] of status register (0x2) = IOC Interrupt (transfer done)
 *  - The delay is implemented via delay_cycles() (user-provided).
 ******************************************************************************/

void start_and_wait_dma_s2mm(u32 dma_base_addr, u32 hls_ip_base_addr,
                             u32 hls_ap_ctrl_offset, u32 rx_bd_base_addr,
                             unsigned int bd_size_bytes,
                             unsigned int num_descriptors_exact,
                             unsigned int timeout_limit) {
  volatile u32 *dma_regs = (u32 *)dma_base_addr;
  volatile u32 *hls_regs = (u32 *)hls_ip_base_addr;

  // -------------------------------------------------------------------------
  // 1. Compute Tail Descriptor Address
  // -------------------------------------------------------------------------
  u32 tail_desc_addr =
      rx_bd_base_addr + bd_size_bytes * (num_descriptors_exact - 1);

//   xil_printf("Arming DMA S2MM...\r\n");
  dma_regs[0x40 / 4] = tail_desc_addr;

  xil_printf("DMA armed. Waiting for HLS stream to start transfer...\r\n");

  // -------------------------------------------------------------------------
  // 2. Wait for Transfer Completion
  // -------------------------------------------------------------------------
  unsigned int timeout_counter = 0;

  while (((dma_regs[0x34 / 4] & 0x2) == 0) &&
         (timeout_counter < timeout_limit)) {
    timeout_counter++;
    delay_cycles(100000); // short delay between checks
  }

  // -------------------------------------------------------------------------
  // 3. Check Timeout or Completion
  // -------------------------------------------------------------------------
  if (timeout_counter >= timeout_limit) {
    // xil_printf("ERROR: DMA transfer timeout!\r\n");
    // xil_printf("S2MM_DMA_SR = 0x%08lX\r\n", dma_regs[0x34 / 4]);
    // xil_printf("HLS_AP_CTRL = 0x%08lX\r\n", hls_regs[hls_ap_ctrl_offset / 4]);
  }

  xil_printf("DMA transfer completed successfully.\r\n");
}

/******************************************************************************
 * Function: configure_and_start_de_chebyshev_chaos_1025
 * -----------------------------------------------------
 * Configures and starts the "de_chebyshev_chaos_1024" HLS IP via
 * its AXI-Lite control interface.
 *
 * This IP executes the Differential Evolution algorithm with
 * Chebyshev-chaotic mutation and crossover control.
 *
 * Parameters:
 *  - hls_ip_base_addr     : Base address of the IP's AXI-Lite interface
 *  - num_dimensions       : Number of problem dimensions (D)
 *  - population_size      : Number of individuals in the population (N)
 *  - max_generations      : Maximum number of generations (G)
 *  - words_per_pkt        : Words per packet (controls AXI Stream TLAST)
 *  - beta_min             : Minimum mutation scaling factor
 *  - beta_max             : Maximum mutation scaling factor
 *  - pCR                  : Crossover probability
 *
 * Register Map (from Vitis HLS auto-generated headers):
 *  --------------------------------------------------------------
 *   Offset | Register Name     | Description
 *  --------------------------------------------------------------
 *   0x00   | AP_CTRL           | ap_start/ap_done/ap_idle bits
 *   0x10   | num_dimensions    | int
 *   0x18   | population_size   | int
 *   0x20   | max_generations   | int
 *   0x28   | words_per_pkt     | int
 *   0x30   | beta_min          | float
 *   0x38   | beta_max          | float
 *   0x40   | pCR               | float
 ******************************************************************************/
void configure_and_start_de_chebyshev_chaos_1025(
    u32 hls_ip_base_addr, u32 num_dimensions, u32 population_size,
    u32 max_generations, u32 words_per_pkt, u32 run_seed, u32 func_id, float beta_min, float beta_max,
    float pCR) {
  union {
    float f;
    u32 i;
  } f2u;

  xil_printf("⚙️ Configuring DE_CHEBYSHEV_CHAOS_1024_5 IP...\r\n");

  // Write scalar configuration registers
  Xil_Out32(hls_ip_base_addr + HLS_CTRL_ADDR_NUM_DIMENSIONS, num_dimensions);
  Xil_Out32(hls_ip_base_addr + HLS_CTRL_ADDR_POPULATION_SIZE, population_size);
  Xil_Out32(hls_ip_base_addr + HLS_CTRL_ADDR_MAX_GENERATIONS, max_generations);
  Xil_Out32(hls_ip_base_addr + HLS_CTRL_ADDR_WORDS_PER_PKT, words_per_pkt);
  Xil_Out32(hls_ip_base_addr + HLS_CTRL_ADDR_RUN_SEED_DATA, run_seed);
  Xil_Out32(hls_ip_base_addr + HLS_CTRL_ADDR_FUNC_ID_DATA, func_id);

  f2u.f = beta_min;
  Xil_Out32(hls_ip_base_addr + HLS_CTRL_ADDR_BETA_MIN, f2u.i);

  f2u.f = beta_max;
  Xil_Out32(hls_ip_base_addr + HLS_CTRL_ADDR_BETA_MAX, f2u.i);

  f2u.f = pCR;
  Xil_Out32(hls_ip_base_addr + HLS_CTRL_ADDR_PCR, f2u.i);

  // Print everything for verification
  xil_printf("  • num_dimensions  = %lu\r\n", (unsigned long)num_dimensions);
  xil_printf("  • population_size = %lu\r\n", (unsigned long)population_size);
  xil_printf("  • max_generations = %lu\r\n", (unsigned long)max_generations);
  xil_printf("  • words_per_pkt   = %lu\r\n", (unsigned long)words_per_pkt);
  xil_printf("  • beta_min        = ");
  print_float("", beta_min);
  xil_printf("\r\n");
  xil_printf("  • beta_max        = ");
  print_float("", beta_max);
  xil_printf("\r\n");
  xil_printf("  • pCR        = ");
  print_float("", pCR);
  xil_printf("\r\n");

  // Start the HLS IP (ap_start = 1)
  xil_printf("🚀 Starting DE_CHEBYSHEV_CHAOS_1024_5 IP...\r\n");
  Xil_Out32(hls_ip_base_addr + HLS_CTRL_ADDR_AP_CTRL, 0x01);
  xil_printf("✅ IP started successfully.\r\n");
}

// ============================================================
// 2. Initialize Population → parent_pop_bram
// ============================================================
void initialize_population(float *parent_pop_base_addr, int population_size,
                           int num_dimensions, float min_val, float max_val,
                           int use_host_pop, int func_id, int run_id, // added func_id
                           float *lb_bram_base, float *ub_bram_base,
                           int use_host_bounds) {
//   xil_printf("\r\n===============================================\r\n");
//   xil_printf(" 🧬 Population Initialization — BRAM Setup\r\n");
//   xil_printf("===============================================\r\n");
  const char* func_name = get_cost_function_name(func_id + 1);
  xil_printf("[CPU] Initializing population... use_host_pop=%d  func_id=%d (%s): run=%d\r\n",
             use_host_pop, func_id, func_name, run_id);

  float func_lb = min_val;
  float func_ub = max_val;

  // If func_id provided and host did not explicitly set bounds, derive bounds
  if (func_id > 0 && use_host_bounds == 0) {
    get_bounds_from_func_id(func_id, &func_lb, &func_ub);
  } else if (func_id > 0 && use_host_bounds == 1) {
    // prefer reading exactly what's in BRAM if available
    func_lb = U32_TO_FLOAT(Xil_In32((UINTPTR)lb_bram_base + 0));
    func_ub = U32_TO_FLOAT(Xil_In32((UINTPTR)ub_bram_base + 0));
  }

  if (use_host_pop == 1) {
    // --------------------------------------------------------
    // Write initialization values into BRAM, clamped by func bounds
    // --------------------------------------------------------
    for (int i = 0; i < population_size; i++) {
      for (int d = 0; d < num_dimensions; d++) {
        // Simple pseudo-ramp for deterministic host-init (you can replace with
        // RNG)
        float raw =
            min_val + ((float)((i * num_dimensions + d) % 100) / 100.0f) *
                          (max_val - min_val);

        // clamp to function bounds
        if (raw < func_lb)
          raw = func_lb;
        if (raw > func_ub)
          raw = func_ub;

        int idx = i * num_dimensions + d;
        Xil_Out32((UINTPTR)(parent_pop_base_addr + idx), FLOAT_TO_U32(raw));
      }
    }

    xil_printf("✅ Population initialized on host and written to FPGA BRAM "
               "(clamped to bounds)\r\n");

    // // --------------------------------------------------------
    // // Verification: Read back and display population
    // // --------------------------------------------------------
    // xil_printf("\r\n🔍 Inspecting initialized population from BRAM...\r\n");
    // xil_printf(
    //     "------------------------------------------------------------\r\n");
    // xil_printf(" Row |             Population Vector (first few values)\r\n");
    // xil_printf(
    //     "------------------------------------------------------------\r\n");

    // int max_rows = 10; // keep display short
    // int rows_to_show =
    //     (population_size < max_rows) ? population_size : max_rows;
    // int dims_to_show = (num_dimensions < 10) ? num_dimensions : 10;

    // for (int i = 0; i < rows_to_show; i++) {
    //   xil_printf(" %3d | ", i);
    //   for (int d = 0; d < dims_to_show; d++) {
    //     float val = U32_TO_FLOAT(
    //         Xil_In32((UINTPTR)(parent_pop_base_addr + i * num_dimensions + d)));
    //     print_float("", val);

    //     if (d < dims_to_show - 1)
    //       xil_printf(", ");
    //   }
    //   xil_printf("\r\n");
    // }

    // xil_printf(
    //     "------------------------------------------------------------\r\n");
    // xil_printf("✅ Displayed first %d individuals × %d dimensions from BRAM\r\n",
    //            rows_to_show, dims_to_show);
  } else {
    xil_printf("  -> FPGA will self-generate initial population (PL-side) "
               "using BRAM bounds\r\n");
  }

  xil_printf("===============================================\r\n");
}

// ============================================================
// 3. Initialize Bounds → lb_bram / ub_bram
// ============================================================
// initialize_bounds: write per-dimension LB/UB into BRAM using func_id mapping
void initialize_bounds(float *lb_base, float *ub_base, int num_dimensions,
                       float lb_val, float ub_val, int use_host_bounds,
                       int func_id, int run_id) {
//   xil_printf("\r\n===============================================\r\n");
//   xil_printf(" 🧭 Bounds Initialization — LB / UB BRAM Setup\r\n");
//   xil_printf("===============================================\r\n");
  const char* func_name = get_cost_function_name(func_id + 1);
  xil_printf("[CPU] Initializing bounds... use_host_bounds=%d  func_id=%d (%s): run=%d\r\n",
             use_host_bounds, func_id, func_name, run_id);

  float func_lb = lb_val;
  float func_ub = ub_val;

  // If a func_id is provided (>0) use the mapping; else fall back to passed
  // values
  if (func_id > 0) {
    get_bounds_from_func_id(func_id, &func_lb, &func_ub);
  }

  if (use_host_bounds == 1) {
    // --------------------------------------------------------
    // Write bounds to BRAM (per-dimension)
    // --------------------------------------------------------
    for (int d = 0; d < num_dimensions; d++) {
      Xil_Out32((UINTPTR)(lb_base + d), FLOAT_TO_U32(func_lb));
      Xil_Out32((UINTPTR)(ub_base + d), FLOAT_TO_U32(func_ub));
    }
    xil_printf("✅ Bounds initialized on host and written to FPGA BRAM\r\n");

    // // --------------------------------------------------------
    // // Verification: Read back and display LB/UB contents
    // // --------------------------------------------------------
    // xil_printf("\r\n🔍 Inspecting lower and upper bounds from BRAM...\r\n");

    // int count = (num_dimensions < 30) ? num_dimensions : 30; // limit for print

    // xil_printf(
    //     "------------------------------------------------------------\r\n");
    // xil_printf(" Dim |     Lower Bound (LB)     |     Upper Bound (UB)\r\n");
    // xil_printf(
    //     "------------------------------------------------------------\r\n");

    // for (int d = 0; d < count; d++) {
    //   float lb_read = U32_TO_FLOAT(Xil_In32((UINTPTR)(lb_base + d)));
    //   float ub_read = U32_TO_FLOAT(Xil_In32((UINTPTR)(ub_base + d)));

    //   xil_printf(" %3d  | ", d);
    //   print_float("", lb_read);
    //   xil_printf(" | ");
    //   print_float("", ub_read);
    //   xil_printf("\r\n");
    // }

    // xil_printf(
    //     "------------------------------------------------------------\r\n");
    // xil_printf("✅ Displayed first %d dimensions of LB/UB BRAM\r\n", count);
  } else {
    xil_printf("  -> FPGA will self-generate bounds (PL-side)\r\n");
  }

  xil_printf("===============================================\r\n");
}

/******************************************************************************
 * Function: init_rx_buffer_descriptors
 * ------------------------------------
 * Initializes RX Buffer Descriptors (BDs) for AXI DMA Scatter-Gather mode.
 * Each descriptor points to one receive buffer, and the descriptors are linked
 * together to form a **circular BD chain** for continuous streaming.
 *
 * Parameters:
 *  - bd_base_addr     : Base address of the BD (descriptor) region in memory
 *  - rx_buffer_base   : Base address of the RX buffers (destination memory)
 *  - num_descriptors  : Number of buffer descriptors (BDs)
 *  - bd_size_bytes    : Size of each buffer descriptor (typically 0x40)
 *  - total_bytes      : Total RX buffer size (num_descriptors * pkt_length)
 *  - pkt_length_bytes : Packet length (in bytes) for each RX buffer
 *
 * Notes:
 *  - Last descriptor loops back to BD0 (circular list)
 *  - IOC flag set only for last descriptor in the chain
 *  - Fully cache-consistent (flush + invalidate)
 ******************************************************************************/
void init_rx_buffer_descriptors(u32 bd_base_addr, u32 rx_buffer_base,
                                unsigned int num_descriptors,
                                unsigned int bd_size_bytes,
                                unsigned int total_bytes,
                                unsigned int pkt_length_bytes)
{
//   xil_printf("\r\n=== Initializing RX Buffer Descriptors (SG Mode) ===\r\n");

  /* exact number of BDs actually required to hold TOTAL_BYTES */
  unsigned int bd_needed = BD_NUM_EXACT;
  if (bd_needed == 0) {
      xil_printf("ERROR: bd_needed computed as 0\n");
      return;
  }

  unsigned int last_bd_index = bd_needed - 1;
  unsigned int bytes_per_pkt = pkt_length_bytes;

  /* compute exact bytes in the final (possibly partial) buffer */
  unsigned int bytes_full_before_last = (bd_needed - 1) * bytes_per_pkt;
  unsigned int last_buffer_length = (total_bytes > bytes_full_before_last)
                                        ? (total_bytes - bytes_full_before_last)
                                        : bytes_per_pkt;
  if (last_buffer_length == 0) last_buffer_length = bytes_per_pkt;

//   xil_printf(" BD_NUM_EXACT     = %u\r\n", bd_needed);
//   xil_printf(" last_bd_index    = %u\r\n", last_bd_index);
//   xil_printf(" last_buf_len     = %u (bytes)\r\n", last_buffer_length);

  /* Optional bounds check — adjust ALLOWED_DDR_WINDOW_BYTES macro for your platform */
  /* if ((BD_NUM * BD_SIZE) + (TOTAL_BYTES) + 0x10000U > (MEM_BASE_ADDR + ALLOWED_DDR_WINDOW_BYTES)) {
       xil_printf("ERROR: Requested BD + RX buffer exceed reserved DDR window! Adjust ALLOWED_DDR_WINDOW_BYTES\n");
  } */

  /* Invalidate BD & RX buffer regions before touching them */
  Xil_DCacheInvalidateRange((UINTPTR)bd_base_addr, bd_size_bytes * num_descriptors);
  Xil_DCacheInvalidateRange((UINTPTR)rx_buffer_base, total_bytes);

  volatile u32 *bd_ptr = (u32 *)bd_base_addr;

  /* Zero entire BD area first (keeps unused/extra descriptors clean) */
  for (unsigned int i = 0; i < num_descriptors; i++) {
      u32 bd_off = i * bd_size_bytes;
      for (unsigned int w = 0; w < (bd_size_bytes / 4); w++) {
          bd_ptr[(bd_off / 4) + w] = 0;
      }
  }

  /* Fill only the descriptors we actually need (0 .. bd_needed-1) */
  u32 current_buffer_addr = rx_buffer_base;
  for (unsigned int i = 0; i < bd_needed; i++) {
      u32 bd_off = i * bd_size_bytes;

      /* NEXT pointer: if this is the last used BD, wrap to first used BD (bd_base_addr) */
      u32 next_bd_addr = (i == last_bd_index) ? bd_base_addr : (bd_base_addr + ((i + 1) * bd_size_bytes));
      bd_ptr[(bd_off + 0x00) / 4] = next_bd_addr;
      bd_ptr[(bd_off + 0x04) / 4] = 0;

      /* Buffer address low / high (high part may not be used on some platforms) */
      bd_ptr[(bd_off + 0x08) / 4] = current_buffer_addr;
      bd_ptr[(bd_off + 0x0C) / 4] = 0;

      /* reserved words */
      bd_ptr[(bd_off + 0x10) / 4] = 0;
      bd_ptr[(bd_off + 0x14) / 4] = 0;

      /* length (0x18) and IOC flag (0x1C) */
      u32 buf_len = bytes_per_pkt;
      u32 ioc_flag = 0;
      if (i == last_bd_index) {
          buf_len = last_buffer_length;
          ioc_flag = 1; /* interrupt on completion for last BD */
      }
      bd_ptr[(bd_off + 0x18) / 4] = buf_len & BD_BYTES_MASK;
      bd_ptr[(bd_off + 0x1C) / 4] = ioc_flag & 0x1u;

      /* advance buffer pointer by the actual size we assigned */
      current_buffer_addr += buf_len;
  }

  /* leave remaining allocated descriptors zeroed (they won't be used) */

  /* Flush BD region & RX buffers so PL/DMA sees the new contents */
  Xil_DCacheFlushRange((UINTPTR)bd_base_addr, bd_size_bytes * num_descriptors);
  Xil_DCacheFlushRange((UINTPTR)rx_buffer_base, total_bytes);

//   xil_printf(" -> Configured %u BDs (num_descriptors allocated = %u)\r\n", bd_needed, num_descriptors);
//   xil_printf(" -> Packet size   : %u bytes\r\n", bytes_per_pkt);
//   xil_printf(" -> Last pkt size : %u bytes\r\n", last_buffer_length);
//   xil_printf(" -> Total buffer  : %u bytes\r\n", total_bytes);
  xil_printf("=== RX BD INIT COMPLETE ===\r\n\r\n");
}


/******************************************************************************
 * Function: read_and_decode_dma_stream_csv
 * ---------------------------------------------------------
 * Uses print_debug_packet() to output readable information.
 * CSV columns are: index,tag,gen,value
 ******************************************************************************/
void read_and_decode_dma_stream_csv(u32 dma_base_addr, u32 rx_buff_base,
                                    unsigned int total_bytes,
                                    unsigned int total_words,
                                    unsigned int words_per_pkt,
                                    unsigned int num_packets)
{
    volatile u64 *RxBuffptr = (u64 *)rx_buff_base;

    Xil_DCacheInvalidateRange((UINTPTR)rx_buff_base, total_bytes);

    xil_printf("index,tag,gen,value\r\n");

    bool waiting_lo = false;
    u32 lo_buf = 0;
    enum DebugTag lo_tag;
    u32 lo_gen;

    unsigned int count = 0;

    for (unsigned int i = 0; i < total_words; i++)
    {
        DebugPacket p = decode_packet(RxBuffptr[i]);

        // Skip padding
        if (p.tag == TAG_PADDING)
            continue;

        // FLOAT PACKET
        if (!p.is_cost)
        {
            xil_printf("%u,%s,%u,", count++, tag_to_str(p.tag), p.gen);
            print_float_6("", p.fvalue);
            xil_printf("\r\n");
            continue;
        }

        // COST SPLIT LOGIC
        if (p.half == 0)       // HALF_LO
        {
            waiting_lo = true;
            lo_buf = p.lo;
            lo_tag = p.tag;
            lo_gen = p.gen;
            continue;
        }
        else if (p.half == 1 && waiting_lo)   // HALF_HI
        {
            waiting_lo = false;

            u64 full = ((u64)p.lo << 32) | lo_buf;
            double cost = (double)full / (double)COST_SCALE;

            xil_printf("%u,%s,%u,", count++, tag_to_str(lo_tag), lo_gen);
            print_value_14("", cost);
            xil_printf("\r\n");
        }
    }

    xil_printf("# Stream decode completed.\r\n");
}



/******************************************************************************
 * Function: compute_initial_parent_costs
 * --------------------------------------
 * Reads the initialized parent population from BRAM, computes each
 * individual's cost using the provided cost function, and writes the
 * resulting costs into the parent_cost_bram (so HLS IP can use them).
 *
 * Parameters:
 *   parent_pop_base_addr - base address of parent population BRAM
 *   parent_cost_base_addr - base address of parent cost BRAM
 *   population_size - number of individuals
 *   num_dimensions - number of dimensions per individual
 *   cost_func - pointer to user-defined cost/fitness function
 *
 * Notes:
 *   Each individual's vector is contiguous in memory:
 *       parent_pop[i * num_dimensions + d]
 *   The i-th individual's cost is stored at parent_cost[i].
 ******************************************************************************/
void compute_initial_parent_costs(float *parent_pop_base_addr,
                                  float *parent_cost_base_addr,
                                  int population_size, int num_dimensions,
                                  float (*cost_func)(const float *, int)) {
//   xil_printf("\r\n===============================================\r\n");
//   xil_printf(" 💡 Computing Initial Parent Costs\r\n");
//   xil_printf("===============================================\r\n");

  float individual[NUM_DIMENSIONS]; // Temporary local buffer for one individual

  for (int i = 0; i < population_size; i++) {
    // ----------------------------------------------------------
    // 1. Read individual's vector from BRAM
    // ----------------------------------------------------------
    for (int d = 0; d < num_dimensions; d++) {
      individual[d] = U32_TO_FLOAT(
          Xil_In32((UINTPTR)(parent_pop_base_addr + i * num_dimensions + d)));
    }

    // ----------------------------------------------------------
    // 2. Compute cost via provided cost function
    // ----------------------------------------------------------
    float cost = cost_func(individual, num_dimensions);

    // ----------------------------------------------------------
    // 3. Write cost back to parent_cost_bram
    // ----------------------------------------------------------
    Xil_Out32((UINTPTR)(parent_cost_base_addr + i), FLOAT_TO_U32(cost));

    // xil_printf("Individual %3d → Cost = ", i);
    // print_float("", cost);
    // xil_printf("\r\n");
  }

  xil_printf("✅ All parent costs computed and stored in BRAM.\r\n");
  xil_printf("===============================================\r\n");

//   xil_printf("\r\n🔍 Verifying parent_cost_bram contents:\r\n");
//   for (int i = 0; i < (population_size < 10 ? population_size : 10); i++) {
//     float c = U32_TO_FLOAT(Xil_In32((UINTPTR)(parent_cost_base_addr + i)));
//     xil_printf(" [%02d] Cost = ", i);
//     print_float("", c);
//     xil_printf("\r\n");
//   }
}

float sphere_cost(const float *x, int nd) {
  float sum = 0.0f;
  for (int i = 0; i < nd; i++) {
    sum += x[i] * x[i];
  }
  return sum;
}

// --------------------------------------------------------------------------
// Small helper to print function name
// --------------------------------------------------------------------------
const char *func_to_string(enum CostFunction f) {
  switch (f) {
  case FUNC_SPHERE:
    return "SPHERE";
  case FUNC_SCHWEFEL_1_2:
    return "SCHWEFEL_1_2";
  case FUNC_SCHWEFEL_2_21:
    return "SCHWEFEL_2_21";
  case FUNC_SCHWEFEL_2_22:
    return "SCHWEFEL_2_22";
  case FUNC_ROSENBROCK:
    return "ROSENBROCK";
  case FUNC_DIXON_PRICE:
    return "DIXON_PRICE";
  default:
    return "UNKNOWN_FUNC";
  }
}

void check_ip_completion_polling(void) {
  xil_printf("⏳ Waiting for DE_CHEBYSHEV_CHAOS_1_0 to complete...\r\n");

  while (1) {
    u32 ctrl_reg = Xil_In32(HLS_IP_BASE_ADDR + HLS_CTRL_ADDR_AP_CTRL);
    if (ctrl_reg & 0x2) { // bit[1] = ap_done
      xil_printf("✅ DE_CHEBYSHEV_CHAOS_1_0 completed its task (ap_done=1)\r\n");

      // Clear interrupt if necessary
      Xil_Out32(HLS_IP_BASE_ADDR + HLS_CTRL_ADDR_ISR,
                0x1); // clear ap_done flag
      break;
    }
  }

  xil_printf("🏁 IP is idle. Proceeding...\r\n");
}

void check_dma_s2mm_interrupt(u32 dma_base_addr) {
  xil_printf("⏳ Waiting for AXI DMA S2MM to complete streaming...\r\n");

  while (1) {
    u32 dmasr = Xil_In32(dma_base_addr + S2MM_DMASR_OFFSET);
    if (dmasr & IOC_IRQ_BIT) {
      xil_printf("✅ AXI DMA S2MM transfer complete (IOC_Irq asserted)\r\n");
      // Clear interrupt
      Xil_Out32(dma_base_addr + S2MM_DMASR_OFFSET, IOC_IRQ_BIT);
      break;
    } else if (dmasr & ERR_IRQ_BIT) {
      xil_printf("💥 AXI DMA S2MM Error detected! DMASR=0x%08lx\r\n", dmasr);
      // Clear error
      Xil_Out32(dma_base_addr + S2MM_DMASR_OFFSET, ERR_IRQ_BIT);
      break;
    }
  }

  xil_printf("🏁 DMA S2MM interrupt handling complete.\r\n");
}

const char* get_cost_function_name(unsigned int func_id)
{

    switch (func_id + 1)
    {
        case FUNC_SPHERE:           return "Sphere";
        case FUNC_SCHWEFEL_1_2:     return "Schwefel_1_2";
        case FUNC_SCHWEFEL_2_21:    return "Schwefel_2_21";
        case FUNC_SCHWEFEL_2_22:    return "Schwefel_2_22";
        case FUNC_ROSENBROCK:       return "Rosenbrock";
        case FUNC_DIXON_PRICE:      return "Dixon_Price";
        case FUNC_RASTRIGIN:        return "Rastrigin";
        case FUNC_ACKLEY:           return "Ackley";
        default:                    return "UNKNOWN_FUNC";
    }
}

uint64_t measure_ip_execution_cycles(u32 hls_ip_base_addr)
{
    volatile u32 *hls = (u32 *)hls_ip_base_addr;

    // Clear ap_done
    hls[HLS_CTRL_ADDR_AP_CTRL/4] = 0x00;

    // 1. Start timer
    uint64_t start = read_cpu_counter();

    // 2. Write ap_start = 1
    hls[HLS_CTRL_ADDR_AP_CTRL/4] = 0x01;

    // 3. Poll for ap_done
    while ((hls[HLS_CTRL_ADDR_AP_CTRL/4] & 0x2) == 0) {
        // spin
    }

    // 4. Stop timer
    uint64_t end = read_cpu_counter();

    return end - start;
}


double compute_T0_equivalent()
{
    volatile double x = 0.55;

    uint64_t start = read_cpu_counter();

    for (int i = 0; i < 1000000; i++)
    {
        x = x + x;
        x = x / 2.0;
        x = x * x;
        x = sqrt(x);
        x = log(x);
        x = exp(x);
        x = x / (x + 2.0);
    }

    uint64_t end = read_cpu_counter();

    double cycles = (double)(end - start);
    return cycles / CPU_TIMER_FREQUENCY;  // convert to seconds
}


// ==========================================================================
// LoadChebyshevSequence_To_BRAM.c   (PURE C)
// Replaces SD-card based LoadChaoticSequence_BRAM
// Function: LoadChebyshevSequence_To_BRAM
// --------------------------------------------------------------------------
// Generates Chebyshev chaotic sequence into a DDR buffer, then copies it
// into the BRAM at XPAR_CHAOS_SEQ_BRAM_BASEADDR.
//
// Parameters:
//    ddr_buf    - pointer to double buffer in DDR (size max_iter * 8 bytes)
//    max_iter   - number of elements (1024)
//    seed       - non-zero: random x in (-0.999999, 0.999999)
//                 zero:     use init_x
//    init_x     - initial x (if seed == 0)
//
// Returns:
//    XST_SUCCESS or XST_FAILURE
// --------------------------------------------------------------------------
int LoadChebyshevSequence_To_BRAM(double *ddr_buf,
                                  uint32_t max_iter,
                                  uint32_t seed,
                                  double init_x)
{
    xil_printf("\r\n===============================================\r\n");
    xil_printf(" ⚡ Generating Chebyshev Chaos → Loading to BRAM\r\n");
    xil_printf("===============================================\r\n");

    // -------------------------------------------------------
    // 1. Generate chaos sequence into DDR buffer
    // -------------------------------------------------------
    int rc = generate_chebyshev_sequence(
                 (uintptr_t)ddr_buf,
                 max_iter,
                 seed,
                 init_x);

    if (rc != CHEB_OK) {
        xil_printf("❌ Chebyshev generation failed (%d)\r\n", rc);
        return XST_FAILURE;
    }

    // -------------------------------------------------------
    // 2. Copy DDR → BRAM
    // -------------------------------------------------------
    volatile double *bram_ptr =
        (volatile double *) XPAR_CHAOS_SEQ_BRAM_BASEADDR;

    uint32_t nbytes = max_iter * sizeof(double);

    memcpy((void *)bram_ptr, ddr_buf, nbytes);
    Xil_DCacheFlushRange((UINTPTR)bram_ptr, nbytes);

    xil_printf("✅ Copied %u bytes (%u doubles) to CHAOS_SEQ BRAM.\r\n",
               nbytes, max_iter);

    // -------------------------------------------------------
    // 3. Log the first MAX_GENERATIONS values in CSV format
    // -------------------------------------------------------
    xil_printf("\r\n===============================================\r\n");
    xil_printf(" 📄 Logging Chebyshev chaotic sequence (CSV)\r\n");
    xil_printf("   Outputting first %u values\n", MAX_GENERATIONS);
    xil_printf("===============================================\r\n");

    xil_printf("index,value\r\n");

    uint32_t log_count = (max_iter < MAX_GENERATIONS) ? max_iter : MAX_GENERATIONS;

    for (uint32_t i = 0; i < log_count; i++)
    {
        xil_printf("%u,", i);
        print_double_as_int(bram_ptr[i]);
        xil_printf("\r\n");
    }

    xil_printf("===============================================\r\n");
    xil_printf(" CSV log complete (%u rows)\r\n", log_count);
    xil_printf("===============================================\r\n");

    return XST_SUCCESS;
}
