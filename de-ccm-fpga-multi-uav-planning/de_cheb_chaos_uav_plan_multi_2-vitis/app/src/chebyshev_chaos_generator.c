// ================================================================
// chebyshev_chaos_generator.c  (PURE C, MATLAB-equivalent version)
// ================================================================

#include "chebyshev_chaos_generator.h"
#include "ChaosSequenceStruct_PS.h"
#include "main.h"
#include "math.h"

// Clamp helper ensures acos input stays inside [-1, 1].
static inline double clamp_unit(double v) {
    if (v > 1.0) return 1.0;
    if (v < -1.0) return -1.0;
    return v;
}

int generate_chebyshev_sequence(ChaosSequenceStruct_PS *buf,
                                uint32_t max_iter,
                                uint32_t seed,
                                double init_x)
{
    if (max_iter == 0) {
        xil_printf("Chebyshev: invalid max_iter.\n");
        return CHEB_ERR_ARG;
    }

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
    for (uint32_t i = 0; i < max_iter; i++)
    {
        double ax = clamp_unit(x);
        double theta = acos(ax);

        double nx = cos((double)(i + 1) * theta);

        // Safe conversion
        uint64_t chaos_bits;
        memcpy(&chaos_bits, &nx, sizeof(uint64_t));

        // Pack into AXI word
        u128_word *word = (u128_word *)&buf[i];

        word->lo = chaos_bits;
        word->hi = ((uint64_t)TAG_CHAOS_IN << 60);

        x = nx;
    }
    
    return CHEB_OK;
}


// ==========================================================================
// LoadChebyshevSequence_To_InitStream.c
// --------------------------------------------------------------------------
// Function: LoadChebyshevSequence_To_InitStream
//
// Description:
//   Generates a Chebyshev chaotic sequence on the PS and encodes each
//   double value into TWO 64-bit AXI init-stream words.
//
//   Each double (64-bit IEEE-754) is split into:
//
//       lower 32 bits  → INIT_SEL_CHAOS_SEQ_L
//       upper 32 bits  → INIT_SEL_CHAOS_SEQ_H
//
//   AXI word layout:
//
//       [63:32]  payload (32 bits)
//       [31:3]   address (index i)
//       [2:0]    selector
//
//   The PL reassembles both halves into a full 64-bit double before
//   inserting into chaos_seq BRAM.
//
// Parameters:
//   init_buf  - Pointer to DDR buffer for MM2S DMA
//               (must hold at least max_iter * 2 * 8 bytes)
//   max_iter  - Number of chaotic elements to generate
//   seed      - Non-zero: random initial x
//   init_x    - Used when seed == 0
//
// Returns:
//   XST_SUCCESS / XST_FAILURE
//
// Notes:
//   - This function ONLY prepares DDR init buffer.
//   - DMA is not started here.
//   - Cache is flushed before return.
//   - Selector values must match init_selectors.h.
// ==========================================================================

int LoadChebyshevSequence_To_InitStream(
    ChaosSequenceStruct_PS *init_buf,
    uint32_t max_iter,
    uint32_t seed,
    double init_x)
{
    int rc = generate_chebyshev_sequence(
        init_buf,
        max_iter,
        seed,
        init_x
    );

    if (rc != CHEB_OK)
        return XST_FAILURE;

    // Flush entire 128-bit buffer
    Xil_DCacheFlushRange(
        (UINTPTR)init_buf,
        max_iter * sizeof(ChaosSequenceStruct_PS)
    );

    xil_printf("✅ Chaos sequence packed (128-bit mode)\r\n");
    xil_printf("   Elements : %u\r\n", max_iter);
    xil_printf("   Bytes    : %u\r\n", max_iter * sizeof(ChaosSequenceStruct_PS));

    return XST_SUCCESS;
}
