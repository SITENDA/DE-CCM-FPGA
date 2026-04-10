#include "mutation_engine.h"

LocalId mutate_gene_de_chaos(
    ap_uint<8> d,
    LocalId prev_loc,
    LocalId next_loc,
    LocalId a_loc,
    LocalId b_loc,
    LocalId c_loc,
    float beta
) {
#pragma HLS INLINE

    ConnMask mask_prev = forward_conn_mask[d-1][prev_loc];
    ConnMask mask_next = backward_conn_mask[d+1][next_loc];

    ConnMask valid_mask = mask_prev & mask_next;

    if (valid_mask == 0) {
        valid_mask = mask_prev;
    }

    ap_uint<8> dim_count = dimensions[d].count;
    if (dim_count == 0) return 0;

    ConnMask valid_bits = (dim_count == 32) ? 0xFFFFFFFF : ((1U << dim_count) - 1);
    valid_mask &= valid_bits;

    if (valid_mask == 0) return 0;

    // --------------------------------------------
    // DE / Chebyshev-chaotic target in discrete ID space
    // --------------------------------------------
    float target = (float)a_loc + beta * ((float)b_loc - (float)c_loc);

    if (target < 0.0f) target = 0.0f;
    if (target > (float)(dim_count - 1)) target = (float)(dim_count - 1);

    // --------------------------------------------
    // Choose valid candidate nearest to target
    // --------------------------------------------
    LocalId best_id = 0;
    float best_diff = 1e9f;

    FIND_BEST_VALID:
    for (int k = 0; k < MAX_POINTS_PER_DIM; k++) {
    #pragma HLS UNROLL
        if (k >= dim_count) break;

        if (valid_mask[k]) {
            float diff = hls::fabsf((float)k - target);
            if (diff < best_diff) {
                best_diff = diff;
                best_id = (LocalId)k;
            }
        }
    }

    return best_id;
}
