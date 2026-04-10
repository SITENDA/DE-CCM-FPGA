// ================================================================
// chebyshev_chaos_generator.h  (PURE C HEADER)
// ================================================================

#ifndef CHEBYSHEV_CHAOS_GENERATOR_H
#define CHEBYSHEV_CHAOS_GENERATOR_H

#include <stdint.h>

#define CHEB_OK       0
#define CHEB_ERR_ARG  1
#define CHEB_ERR_ADDR 2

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
int generate_chebyshev_sequence(uintptr_t bram_base_addr,
                                uint32_t max_iter,
                                uint32_t seed,
                                double init_x);

#endif
