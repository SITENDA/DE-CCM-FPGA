#include "random_sequence_generator.h"

// --------------------------------------------------------------------------
// Seeded XORSHIFT Generator (More efficient for FPGA than LFSR)
// --------------------------------------------------------------------------
Seed random_gen(Seed *seed_state)
{
#pragma HLS INLINE
    unsigned int x = *seed_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *seed_state = x; // Update the seed for the next call
    return x;
}

// --------------------------------------------------------------------------
// FPGA-friendly Random Integer Generator (for index selection)
// --------------------------------------------------------------------------
unsigned int random_inter(Seed seed, ap_uint<1> load)
{
#pragma HLS INLINE
    static ap_uint<32> lfsr1;
    if (load == 1)
        lfsr1 = seed;

    bool b_32 = lfsr1.get_bit(31);
    bool b_22 = lfsr1.get_bit(21);
    bool b_2 = lfsr1.get_bit(1);
    bool b_1 = lfsr1.get_bit(0);
    bool new_bit = b_32 ^ b_22 ^ b_2 ^ b_1;

    lfsr1 = lfsr1 >> 1;
    lfsr1.set_bit(31, new_bit);

    return lfsr1.to_uint();
}


// --------------------------------------------------------------------------
// Create Random Integer Sequence using a local register-backed shuffle
// --------------------------------------------------------------------------
void Rand_Seq_Integer(
    unsigned int Rand_Seq[MAX_POP_SIZE],
    unsigned int population_size,
    Seed *local_seed)
{
#pragma HLS INLINE off

    unsigned int seq_local[MAX_POP_SIZE];
#pragma HLS ARRAY_PARTITION variable=seq_local complete dim=1

    // ------------------------------------------------------------
    // Phase 1: load into local registers
    // ------------------------------------------------------------
LOAD_SEQ:
    for (int k = 0; k < MAX_POP_SIZE; k++) {
#pragma HLS UNROLL
        if (k < population_size)
            seq_local[k] = Rand_Seq[k];
        else
            seq_local[k] = 0;
    }

    // ------------------------------------------------------------
    // Phase 2: Fisher-Yates shuffle on register array
    // ------------------------------------------------------------
SHUFFLE_LOOP:
    for (int i = MAX_POP_SIZE - 1; i > 0; i--) {
#pragma HLS PIPELINE II=1

        if (i >= (int)population_size) continue;

        unsigned int rnd = random_gen(local_seed);
        unsigned int j = rnd % (i + 1);

        unsigned int val_i = seq_local[i];
        unsigned int val_j = seq_local[j];

        seq_local[i] = val_j;
        seq_local[j] = val_i;
    }

    // ------------------------------------------------------------
    // Phase 3: write back
    // ------------------------------------------------------------
STORE_SEQ:
    for (int k = 0; k < MAX_POP_SIZE; k++) {
#pragma HLS UNROLL
        if (k < population_size)
            Rand_Seq[k] = seq_local[k];
    }
}



/**
 * Picks a random index 'i' such that options.bit(i) == 1.
 */
LocalId PickRandomBit_NoLoop(ConnMask mask, Seed seed, ap_uint<8> dim_count) {
#pragma HLS INLINE

    if (mask == 0) return 0;

    ap_uint<5> shift = seed % MAX_POINTS_PER_DIM;

    // Rotate mask
    ConnMask rotated = (mask >> shift) | (mask << (32 - shift));

    // Find first set bit
    for (int i = 0; i < MAX_POINTS_PER_DIM; i++) {
    #pragma HLS UNROLL
        if (i >= dim_count) break;

        if (rotated[i]) {
            return (i + shift) & 31;
        }
    }

    return 0;
}

/**
 * Picks a random connectivity index from the pre-stored list.
 */
/**
 * Picks a random connectivity index by reading only from the
 * specific BRAM slot determined by the random selection.
 */
ap_uint<5> PickRandomIndex(
    DimensionId d_id,
    LocalId l_id,
    ConnCount count,
    Seed seed,
    ap_uint<8> dim_count
) {
#pragma HLS INLINE

    if (count == 0) return 0;

    ap_uint<5> selection = seed % count;
    ap_uint<5> picked_id = 0;

    switch(selection) {
        case 0:  picked_id = forward_conn_index_0[d_id][l_id];  break;
        case 1:  picked_id = forward_conn_index_1[d_id][l_id];  break;
        case 2:  picked_id = forward_conn_index_2[d_id][l_id];  break;
        case 3:  picked_id = forward_conn_index_3[d_id][l_id];  break;
        case 4:  picked_id = forward_conn_index_4[d_id][l_id];  break;
        case 5:  picked_id = forward_conn_index_5[d_id][l_id];  break;
        case 6:  picked_id = forward_conn_index_6[d_id][l_id];  break;
        case 7:  picked_id = forward_conn_index_7[d_id][l_id];  break;
        case 8:  picked_id = forward_conn_index_8[d_id][l_id];  break;
        case 9:  picked_id = forward_conn_index_9[d_id][l_id];  break;
        case 10: picked_id = forward_conn_index_10[d_id][l_id]; break;
        case 11: picked_id = forward_conn_index_11[d_id][l_id]; break;
        case 12: picked_id = forward_conn_index_12[d_id][l_id]; break;
        case 13: picked_id = forward_conn_index_13[d_id][l_id]; break;
        case 14: picked_id = forward_conn_index_14[d_id][l_id]; break;
        case 15: picked_id = forward_conn_index_15[d_id][l_id]; break;
        case 16: picked_id = forward_conn_index_16[d_id][l_id]; break;
        case 17: picked_id = forward_conn_index_17[d_id][l_id]; break;
        case 18: picked_id = forward_conn_index_18[d_id][l_id]; break;
        case 19: picked_id = forward_conn_index_19[d_id][l_id]; break;
        case 20: picked_id = forward_conn_index_20[d_id][l_id]; break;
        case 21: picked_id = forward_conn_index_21[d_id][l_id]; break;
        case 22: picked_id = forward_conn_index_22[d_id][l_id]; break;
        case 23: picked_id = forward_conn_index_23[d_id][l_id]; break;
        case 24: picked_id = forward_conn_index_24[d_id][l_id]; break;
        case 25: picked_id = forward_conn_index_25[d_id][l_id]; break;
        case 26: picked_id = forward_conn_index_26[d_id][l_id]; break;
        case 27: picked_id = forward_conn_index_27[d_id][l_id]; break;
        case 28: picked_id = forward_conn_index_28[d_id][l_id]; break;
        case 29: picked_id = forward_conn_index_29[d_id][l_id]; break;
        case 30: picked_id = forward_conn_index_30[d_id][l_id]; break;
        case 31: picked_id = forward_conn_index_31[d_id][l_id]; break;
        default: picked_id = 0; break;
    }

    // ✅ USE PASSED dim_count
    if (picked_id >= dim_count) {
        picked_id = picked_id % dim_count;
    }

    return picked_id;
}


// --------------------------------------------------------------------------
// Chaos-based pseudo-random generator
// --------------------------------------------------------------------------
float chaos_rand(float x, unsigned int salt)
{
#pragma HLS INLINE
    float v = hls::fabsf(hls::sin(x * 12.9898f + salt * 78.233f) * 43758.5453f);
    return v - (int)v;
}

