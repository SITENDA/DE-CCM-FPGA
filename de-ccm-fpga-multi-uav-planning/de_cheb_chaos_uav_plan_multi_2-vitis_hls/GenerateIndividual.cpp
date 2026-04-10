#include "GenerateIndividual.h"

void GenerateIndividual_HLS(
        unsigned int ind_id,
        unsigned int num_dimensions,
        Seed &seed)
{
#pragma HLS INLINE off

    Seed reg_seed = seed;
    LocalId* indPathLocId = parent_pop_local_ids[ind_id];

    // ------------------------------------------------------------
    // Guard
    // ------------------------------------------------------------
    if (num_dimensions == 0) {
        seed = reg_seed;
        return;
    }

    // ------------------------------------------------------------
    // Phase 1: Generate dimension 0 outside the recurrent loop
    // ------------------------------------------------------------
    ap_uint<8> d0_count = dimensions[0].count;
    unsigned int rand_val0 = random_gen(&reg_seed);

    LocalId reg_current_loc = 0;
    if (d0_count > 0) {
        reg_current_loc = (LocalId)(rand_val0 % d0_count);
    }

    indPathLocId[0] = reg_current_loc;

    if (num_dimensions == 1) {
        seed = reg_seed;
        return;
    }

    // ------------------------------------------------------------
    // Carry next dimension count in a register
    // ------------------------------------------------------------
    ap_uint<8> reg_next_dim_count = dimensions[1].count;

GEN_PATH:
    for (ap_uint<8> d = 1; d < MAX_DIMENSIONS; d++) {
#pragma HLS PIPELINE II=2

        if (d >= num_dimensions) break;

        ap_uint<8> prev_d = d - 1;
        unsigned int rand_val = random_gen(&reg_seed);

        // Only one required table read here:
        ConnCount c_count = forward_conn_count[prev_d][reg_current_loc];

        LocalId raw_loc = PickRandomIndex(
            prev_d,
            reg_current_loc,
            c_count,
            rand_val,
            reg_next_dim_count
        );

        LocalId next_loc = 0;
        if (reg_next_dim_count > 0) {
            next_loc = (raw_loc < reg_next_dim_count) ? raw_loc
                                                      : (LocalId)(raw_loc % reg_next_dim_count);
        }

        indPathLocId[d] = next_loc;

        // --------------------------------------------------------
        // Slide state forward
        // --------------------------------------------------------
        reg_current_loc = next_loc;

        if ((d + 1) < num_dimensions) {
            reg_next_dim_count = dimensions[d + 1].count;
        }
    }

    seed = reg_seed;
}


//#include "GenerateIndividual.h"
//
//void GenerateIndividual_HLS(
//        unsigned int ind_id,
//        unsigned int num_dimensions,
//        Seed &seed)
//{
//#pragma HLS INLINE off
//
//    ap_uint<8>  reg_current_loc = 0;
//    Seed reg_seed = seed;
//    LocalId* indPathLocId = parent_pop_local_ids[ind_id];
//
//GEN_PATH:
//    for (ap_uint<8> d = 0; d < MAX_DIMENSIONS; d++) {
//        if (d >= num_dimensions) break;
//
//        LocalId gene_loc_id = 0;
//        DimensionId gene_dim_id = 0;
//
//        ap_uint<8> next_loc;
//        unsigned int rand_val = random_gen(&reg_seed);
//
//        if (d == 0) {
//            // Meta data for Dimension 0
//            ap_uint<8> d0_count = dimensions[0].count;
//
//            next_loc = (d0_count > 0) ? (ap_uint<8>)(rand_val % d0_count) : (ap_uint<8>)0;
//        }
//        else {
//            // Previous dimension index is d-1
//            ap_uint<8> prev_d = d - 1;
//
//            ap_uint<8> next_dim_count = dimensions[d].count;
//            ConnCount c_count = forward_conn_count[prev_d][reg_current_loc];
//
//            LocalId raw_loc = PickRandomIndex(
//                prev_d,
//                reg_current_loc,
//                c_count,
//                rand_val,
//                next_dim_count
//            );
//
//            // optional safety (can remove later if confident)
//            next_loc = (raw_loc < next_dim_count) ? raw_loc : (raw_loc % next_dim_count);
//
//        }
//
//        reg_current_loc = next_loc;
//
//        gene_loc_id   = reg_current_loc;
//        gene_dim_id  = d;
//
//        indPathLocId[d] 		= gene_loc_id;
//
//    }
//
//    seed = reg_seed;
//}
//
//
