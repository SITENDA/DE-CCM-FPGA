// ================================================================
// chebyshev_chaos_generator.h  (PURE C HEADER)
// ================================================================

#ifndef CHEBYSHEV_CHAOS_GENERATOR_H
#define CHEBYSHEV_CHAOS_GENERATOR_H

#include <stdint.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <xstatus.h>

#include "ChaosSequenceStruct_PS.h"
#include "xil_printf.h"
#include "xil_cache.h"
#include "xparameters.h"
#include "dma_config.h"
#include "printers.h"
#include "init_selectors.h"

#define CHEB_OK       0
#define CHEB_ERR_ARG  1
#define CHEB_ERR_ADDR 2

#define CHAOS_INIT 0.75f

/*
 * generate_chebyshev_sequence
 *
 * Parameters:
 *   bram_base_addr - Address to write doubles into.
 *                    If 0 → use XPAR_CHAOS_SEQ_BRAM_BASEADDR
 *   max_iter       - Number of iterations (1024)
 *   seed           - Non-zero → generates initial x uniformly in (-0.999999, 0.999999)
 *                    Zero → use init_x
 *   init_x         - Used only when seed == 0
 *
 * Returns CHEB_OK or error code.
 */
int generate_chebyshev_sequence(
    ChaosSequenceStruct_PS *buf,
    uint32_t max_iter,
    uint32_t seed,
    double init_x
);

int LoadChebyshevSequence_To_InitStream(
    ChaosSequenceStruct_PS *init_buf,
    uint32_t max_iter,
    uint32_t seed,
    double init_x);

static inline uint64_t double_to_61b(double v)
{
    union {
        double d;
        uint64_t u;
    } cvt;

    cvt.d = v;

    // Drop 3 LSBs (mantissa noise)
    return (cvt.u >> 3);
}


#endif
