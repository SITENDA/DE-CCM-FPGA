// ================================================================
// chebyshev_chaos_generator.c  (PURE C, MATLAB-equivalent version)
// ================================================================

#include "chebyshev_chaos_generator.h"

#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#include "xil_printf.h"
#include "xil_cache.h"
#include "xparameters.h"

// Clamp helper ensures acos input stays inside [-1, 1].
static inline double clamp_unit(double v) {
    if (v > 1.0) return 1.0;
    if (v < -1.0) return -1.0;
    return v;
}

int generate_chebyshev_sequence(uintptr_t bram_base_addr,
                                uint32_t max_iter,
                                uint32_t seed,
                                double init_x)
{
    if (max_iter == 0) {
        xil_printf("Chebyshev: invalid max_iter.\n");
        return CHEB_ERR_ARG;
    }

#ifndef XPAR_CHAOS_SEQ_BRAM_BASEADDR
    if (bram_base_addr == 0) {
        xil_printf("ERROR: BRAM base address not provided and no XPAR_CHAOS_SEQ_BRAM_BASEADDR defined.\n");
        return CHEB_ERR_ADDR;
    }
#else
    if (bram_base_addr == 0)
        bram_base_addr = (uintptr_t)XPAR_CHAOS_SEQ_BRAM_BASEADDR;
#endif

    volatile double *bram_ptr = (volatile double *) bram_base_addr;

    const double low  = -0.999999;
    const double high =  0.999999;

    // ---------------------------------------------
    // Determine initial x just like Python:
    // x = np.random.uniform(-0.999999, 0.999999)
    // ---------------------------------------------
    double x;

    if (seed != 0) {
        srand(seed);
        double u = (double) rand() / ((double) RAND_MAX + 1.0);
        x = low + u * (high - low);
    } else {
        if (!isfinite(init_x)) init_x = 0.0;
        if (init_x <= low) x = low + 1e-12;
        else if (init_x >= high) x = high - 1e-12;
        else x = init_x;
    }

    x = clamp_unit(x);

    // ---------------------------------------------
    // MATLAB Chebyshev chaotic map:
    //     x(i+1) = cos( i * acos(x(i)) )
    //
    // MATLAB indexing: i = 1..Max_iter
    // C indexing:      i = 0..max_iter-1
    //
    // So multiplier = (i+1)
    // ---------------------------------------------
    for (uint32_t i = 0; i < max_iter; i++) {

        double ax = clamp_unit(x);
        double theta = acos(ax);

        double nx = cos((double)(i + 1) * theta);

        bram_ptr[i] = nx;   // store updated value
        x = nx;
    }

    // Make sure PL sees the updated values
    Xil_DCacheFlushRange(bram_base_addr, max_iter * sizeof(double));

    return CHEB_OK;
}
