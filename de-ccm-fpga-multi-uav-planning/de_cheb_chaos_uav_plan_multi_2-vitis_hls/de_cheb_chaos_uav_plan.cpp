//==========================================================================
//  File: de_cheb_chaos_uav_plan.cpp (FINAL CLEAN VERSION)
//==========================================================================

#include "de_cheb_chaos_uav_plan.h"
#include "stream_data_out.h"
#include "env_memory.h"
#include "load_environment_from_stream.h"
#include "initialize_population.h"
#include "random_sequence_generator.h"
#include "bind_memories.h"
#include "mutation_engine.h"
#include "CalculateMultiObjectiveFitness.h"

void de_cheb_chaos_uav_plan(
    hls::stream<AXI_VAL> &out_stream,
    hls::stream<AXI_VAL_128> &init_stream,

    float start_x_final,
    float start_y_final,
    float target_x_final,
    float target_y_final,

    unsigned int population_size,
    unsigned int num_generations,
    unsigned int num_dimensions,

    unsigned int num_gen_seeds,
    unsigned int num_pop_seeds,
    unsigned int max_waypoints_per_dim,

    float beta_min,
    float beta_max,
    float pCR,

    unsigned int words_per_pkt
)
{
#pragma HLS INLINE off

    // -------------------------------------------------------------------------
	// AXI Control & Streams
	// -------------------------------------------------------------------------
	#pragma HLS INTERFACE axis port=out_stream
	#pragma HLS INTERFACE axis port=init_stream

	#pragma HLS INTERFACE s_axilite port=start_x_final bundle=CTRL_BUS
	#pragma HLS INTERFACE s_axilite port=start_y_final bundle=CTRL_BUS
	#pragma HLS INTERFACE s_axilite port=target_x_final bundle=CTRL_BUS
	#pragma HLS INTERFACE s_axilite port=target_y_final bundle=CTRL_BUS

	#pragma HLS INTERFACE s_axilite port=beta_min bundle=CTRL_BUS
	#pragma HLS INTERFACE s_axilite port=beta_max bundle=CTRL_BUS
	#pragma HLS INTERFACE s_axilite port=pCR bundle=CTRL_BUS

	#pragma HLS INTERFACE s_axilite port=population_size bundle=CTRL_BUS
	#pragma HLS INTERFACE s_axilite port=num_generations bundle=CTRL_BUS
	#pragma HLS INTERFACE s_axilite port=num_dimensions bundle=CTRL_BUS
	#pragma HLS INTERFACE s_axilite port=num_gen_seeds bundle=CTRL_BUS
	#pragma HLS INTERFACE s_axilite port=num_pop_seeds bundle=CTRL_BUS
	#pragma HLS INTERFACE s_axilite port=max_waypoints_per_dim bundle=CTRL_BUS

	#pragma HLS INTERFACE s_axilite port=words_per_pkt bundle=CTRL_BUS

	#pragma HLS INTERFACE s_axilite port=return bundle=CTRL_BUS

    bind_memories();

    unsigned int num_chaos_loaded_index = 0;
    unsigned int num_dimensions_loaded_index = 0;
    unsigned int num_waypoints_loaded_index = 0;
    unsigned int num_gen_seeds_loaded_index = 0;
    unsigned int num_pop_seeds_loaded_index = 0;
    unsigned int words_received = 0;

    // ------------------------------------------------------------
    // Load environment
    // ------------------------------------------------------------
    load_environment_from_stream(
        init_stream,
        num_generations,
        num_dimensions,
        num_gen_seeds,
        num_pop_seeds,
        words_per_pkt,
        num_chaos_loaded_index,
        num_gen_seeds_loaded_index,
        num_pop_seeds_loaded_index,
        num_dimensions_loaded_index,
        num_waypoints_loaded_index,
        words_received
    );

    // ------------------------------------------------------------
    // Initialize population
    // ------------------------------------------------------------
    initialize_population(population_size,
    		num_dimensions,
    		start_x_final,
            start_y_final,
            target_x_final,
            target_y_final
        );

    // ============================================================
    // 🔥 GENERATION 0 (INITIAL POPULATION)
    // ============================================================

    float gen0_best_cost = 1e9f;
    int gen0_best_idx = 0;

    INIT_POP_BEST_LOOP:
    for (int i = 0; i < MAX_POP_SIZE; i++) {
    #pragma HLS PIPELINE II=1

        if (i >= population_size) break;

        float cost = parent_pop_fitness[i];

        if (cost < gen0_best_cost) {
            gen0_best_cost = cost;
            gen0_best_idx = i;
        }
    }

    // Store as generation 0
    best_cost_per_gen[0] = gen0_best_cost;

    STORE_GEN0_BEST:
    for (int d = 0; d < MAX_DIMENSIONS; d++) {
    #pragma HLS PIPELINE II=1
        if (d >= num_dimensions) break;
        best_individual_per_gen[0][d] = parent_pop_local_ids[gen0_best_idx][d];
    }

    // Initialize global best
    global_best_cost = gen0_best_cost;

    INIT_GLOBAL_BEST:
    for (int d = 0; d < MAX_DIMENSIONS; d++) {
    #pragma HLS PIPELINE II=1
        if (d >= num_dimensions) break;
        global_best_individual[d] = parent_pop_local_ids[gen0_best_idx][d];
    }

    // ============================================================
    // 🔥 STREAM GENERATION 0 (MATCHES LOOP FORMAT EXACTLY)
    // ============================================================

    stream_out_float(out_stream, 0.0f, TAG_DEBUG_BEST_START, 0);

    // ------------------------------------------------------------
    // PACK BEST INDIVIDUAL
    // ------------------------------------------------------------
    ap_uint<64> packed_words_gen0[10];
    #pragma HLS ARRAY_PARTITION variable=packed_words_gen0 complete

    pack_individual_bits(
        packed_words_gen0,
        best_individual_per_gen[0],
        num_dimensions
    );

    // ------------------------------------------------------------
    // GEN START
    // ------------------------------------------------------------
    ap_uint<64> tag_word_gen0;

    pack_tag_word(tag_word_gen0, TAG_DEBUG_GEN_START, 0);
    stream_out_raw(out_stream, tag_word_gen0, 0);

    // ------------------------------------------------------------
    // STREAM GENES
    // ------------------------------------------------------------
    for (int w = 0; w < 10; w++) {
    #pragma HLS PIPELINE II=1
        stream_out_raw(out_stream, packed_words_gen0[w], 0);
    }

    // ------------------------------------------------------------
    // GEN END
    // ------------------------------------------------------------
    pack_tag_word(tag_word_gen0, TAG_DEBUG_GEN_END, 0);
    stream_out_raw(out_stream, tag_word_gen0, 0);

    // ------------------------------------------------------------
    // CLOSE BEST BLOCK (same as loop)
    // ------------------------------------------------------------
    stream_out_float(out_stream, 0.0f, TAG_DEBUG_BEST_END, 0);

    // ------------------------------------------------------------
    // 🔥 STREAM BEST FITNESS (CRITICAL FIX)
    // ------------------------------------------------------------
    ap_uint<64> best_word_gen0 = 0;

    ap_uint<32> best_bits_gen0 = *((ap_uint<32>*)&gen0_best_cost);

    best_word_gen0.range(31, 0) = best_bits_gen0;
    best_word_gen0.range(55, 46) = (ap_uint<10>)0;  // GEN = 0
    best_word_gen0.range(63, 56) = TAG_BEST_INDIVIDUAL_COST;

    stream_out_raw(out_stream, best_word_gen0, 0);

    // ------------------------------------------------------------
    // FINAL END TAG (MATCH LOOP EXACTLY)
    // ------------------------------------------------------------
    stream_out_float(out_stream, 0.0f, TAG_DEBUG_BEST_END, 0);

    // ============================================================
    // MAIN EVOLUTION LOOP
    // ============================================================
    GEN_LOOP:
    for (int gen = 1; gen < MAX_GENERATIONS; gen++) {

    #pragma HLS LOOP_TRIPCOUNT max=MAX_GENERATIONS

        if (gen >= num_generations) break;

        float chaotic_a = (float)chaos_seq[gen];

        // --------------------------------------------------------
        // Select anchor index using chaos (FIXED)
        // --------------------------------------------------------
        int idx_a_global = (int)(chaotic_a * population_size) % population_size;

        // --------------------------------------------------------
        // Random permutation
        // --------------------------------------------------------
        unsigned int rand_indices[MAX_POP_SIZE];
        #pragma HLS ARRAY_PARTITION variable=rand_indices cyclic factor=8

        for (int t = 0; t < MAX_POP_SIZE; t++) {
            if (t >= population_size) break;
            rand_indices[t] = t;
        }

        Rand_Seq_Integer(rand_indices, population_size, &gen_seeds[gen]);

        float gen_best_cost = 1e9f;
        int gen_best_idx = 0;

        // ========================================================
        // POPULATION LOOP
        // ========================================================
        POP_LOOP:
        for (unsigned int i = 0; i < MAX_POP_SIZE; i++) {

        #pragma HLS LOOP_TRIPCOUNT max=MAX_POP_SIZE

            if (i >= population_size) break;

            // --- FIX: avoid collision with i ---
            int idx_a = idx_a_global;
            if (idx_a == (int)i)
                idx_a = (idx_a + 1) % population_size;

            float chaos_local = chaos_rand(chaotic_a, i);
            float beta = beta_min + chaos_local * (beta_max - beta_min);

            // ----------------------------------------------------
            // Select b and c
            // ----------------------------------------------------
            int b = -1, c = -1;

            for (int t = 0; t < MAX_POP_SIZE; t++) {
                if (t >= population_size) break;

                int idx = rand_indices[t];
                if (idx != (int)i && idx != idx_a) {
                    if (b == -1) b = idx;
                    else { c = idx; break; }
                }
            }

            int j0 = (int)(chaos_rand(chaotic_a, (float)i) * num_dimensions) % num_dimensions;

            // ----------------------------------------------------
            // Prefetch window
            // ----------------------------------------------------
            LocalId prev_parent_loc = (LocalId)0;
            LocalId curr_parent_loc = parent_pop_local_ids[i][0];
            LocalId next_parent_loc = (num_dimensions > 1) ? parent_pop_local_ids[i][1] : (LocalId)0;

            ap_uint<8> curr_dim_count = dimensions[0].count;
            ap_uint<8> next_dim_count = (num_dimensions > 1) ? dimensions[1].count : (ap_uint<8>)0;

            // ------------------------------------------------------------
            // Mutation tracking
            // ------------------------------------------------------------
            bool mutated_flags[MAX_DIMENSIONS];
            #pragma HLS ARRAY_PARTITION variable=mutated_flags complete

            int mutation_count = 0;
            int required_mutations = (int)(pCR * num_dimensions);
            if (required_mutations < 1) required_mutations = 1;

            // Initialize flags
            INIT_MUT_FLAGS:
            for (int m = 0; m < MAX_DIMENSIONS; m++) {
            #pragma HLS UNROLL
                mutated_flags[m] = false;
            }

            // ====================================================
            // MUTATION + CROSSOVER
            // ====================================================
            MUTATION_LOOP:
            for (unsigned int d = 0; d < MAX_DIMENSIONS; d++) {

            #pragma HLS PIPELINE II=1

                if (d >= num_dimensions) break;

                bool mutated_any = false;

                LocalId prev_loc = (d > 0) ? prev_parent_loc : (LocalId)0;
                LocalId next_loc = (d < num_dimensions - 1) ? next_parent_loc : (LocalId)0;

                LocalId a_loc = parent_pop_local_ids[idx_a][d];
                LocalId b_loc = parent_pop_local_ids[b][d];
                LocalId c_loc = parent_pop_local_ids[c][d];

                LocalId y;

                if (d == 0) {
                    float target = a_loc + beta * (b_loc - c_loc);
                    if (target < 0) target = 0;
                    if (target > (float)(curr_dim_count - 1)) target = curr_dim_count - 1;
                    y = (LocalId)((int)(target + 0.5f));
                }
                else if (d == num_dimensions - 1) {

                    ConnMask mask_prev = forward_conn_mask[d-1][prev_loc];
                    ConnMask valid_mask = mask_prev;

                    if (valid_mask == 0) {
                        y = curr_parent_loc;
                    } else {
                        float target = a_loc + beta * (b_loc - c_loc);
                        if (target < 0) target = 0;
                        if (target > (float)(curr_dim_count - 1)) target = curr_dim_count - 1;

                        LocalId best = 0;
                        float best_diff = 1e9f;

                        for (int k = 0; k < MAX_POINTS_PER_DIM; k++) {
                        #pragma HLS UNROLL
                            if (k >= curr_dim_count) break;

                            if (valid_mask[k]) {
                                float diff = hls::fabsf((float)k - target);
                                if (diff < best_diff) {
                                    best_diff = diff;
                                    best = (LocalId)k;
                                }
                            }
                        }
                        y = best;
                    }
                }
                else {
                    y = mutate_gene_de_chaos(
                        d, prev_loc, next_loc,
                        a_loc, b_loc, c_loc, beta
                    );
                }

                // ---------- CROSSOVER (FIXED) ----------
                float randv = chaos_rand(chaotic_a + i, d + gen);
                LocalId z = ((randv <= pCR) || (d == j0)) ? (LocalId)y : (LocalId)curr_parent_loc;

                trial_pop_local_ids[i][d] = z;

                if (z != curr_parent_loc && !mutated_flags[d]) {
                    mutated_flags[d] = true;
                    mutation_count++;
                }

                // Slide window
                prev_parent_loc = curr_parent_loc;
                curr_parent_loc = next_parent_loc;
                curr_dim_count  = next_dim_count;

                if ((d + 2) < num_dimensions) {
                    next_parent_loc = parent_pop_local_ids[i][d + 2];
                    next_dim_count  = dimensions[d + 2].count;
                }
            }

            // ------------------------------------------------------------
            // 🔥 FORCE ADDITIONAL MUTATIONS IF NEEDED
            // ------------------------------------------------------------
            FORCE_MUTATION_LOOP:
            for (int attempt = 0; attempt < MAX_DIMENSIONS; attempt++) {

            #pragma HLS PIPELINE II=1

                if (mutation_count >= required_mutations)
                    break;

                int d_force = (int)(chaos_rand(chaotic_a, i + gen + attempt) * num_dimensions);

                if (d_force >= (int)num_dimensions)
                    continue;

                // 🚫 Skip already mutated dimensions
                if (mutated_flags[d_force])
                    continue;

                LocalId prev_loc = (d_force > 0)
                    ? parent_pop_local_ids[i][d_force - 1]
                    : (LocalId)0;

                LocalId next_loc = (d_force < (int)num_dimensions - 1)
                    ? parent_pop_local_ids[i][d_force + 1]
                    : (LocalId)0;

                LocalId a_loc = parent_pop_local_ids[idx_a][d_force];
                LocalId b_loc = parent_pop_local_ids[b][d_force];
                LocalId c_loc = parent_pop_local_ids[c][d_force];

                LocalId y_force = mutate_gene_de_chaos(
                    d_force,
                    prev_loc,
                    next_loc,
                    a_loc,
                    b_loc,
                    c_loc,
                    beta
                );

                // Only count if it actually changes
                if (y_force != parent_pop_local_ids[i][d_force]) {
                    trial_pop_local_ids[i][d_force] = y_force;
                    mutated_flags[d_force] = true;
                    mutation_count++;
                }
            }

            // ----------------------------------------------------
            // FITNESS
            // ----------------------------------------------------
            float fitness = CalculateMultiObjectiveFitness_HLS(
                    trial_pop_local_ids[i],
                    num_dimensions,
                    start_x_final,
                    start_y_final,
                    target_x_final,
                    target_y_final
                );

            // ----------------------------------------------------
            // SELECTION
            // ----------------------------------------------------
            if (fitness < parent_pop_fitness[i]) {
                parent_pop_fitness[i] = fitness;

                for (int d = 0; d < num_dimensions; d++) {
                #pragma HLS PIPELINE II=1
                    parent_pop_local_ids[i][d] = trial_pop_local_ids[i][d];
                }
            }

            // Track best
            if (parent_pop_fitness[i] < gen_best_cost) {
                gen_best_cost = parent_pop_fitness[i];
                gen_best_idx = i;
            }
        }

        // --------------------------------------------------------
        // STORE BEST
        // --------------------------------------------------------
        best_cost_per_gen[gen] = gen_best_cost;

        for (int d = 0; d < num_dimensions; d++) {
        #pragma HLS PIPELINE II=1
            best_individual_per_gen[gen][d] = parent_pop_local_ids[gen_best_idx][d];
        }

        if (gen == 0 || gen_best_cost < global_best_cost) {
            global_best_cost = gen_best_cost;

            for (int d = 0; d < num_dimensions; d++) {
            #pragma HLS PIPELINE II=1
                global_best_individual[d] = parent_pop_local_ids[gen_best_idx][d];
            }
        }

        // --------------------------------------------------------
        // STREAM BEST
        // --------------------------------------------------------
        stream_out_float(out_stream, 0.0f, TAG_DEBUG_BEST_START, 0);

        ap_uint<64> packed_words[10];
        #pragma HLS ARRAY_PARTITION variable=packed_words complete

        pack_individual_bits(
            packed_words,
            best_individual_per_gen[gen],
            num_dimensions
        );

        ap_uint<64> tag_word;

        pack_tag_word(tag_word, TAG_DEBUG_GEN_START, gen);
        stream_out_raw(out_stream, tag_word, 0);

        for (int w = 0; w < 10; w++) {
        #pragma HLS PIPELINE II=1
            stream_out_raw(out_stream, packed_words[w], 0);
        }

        pack_tag_word(tag_word, TAG_DEBUG_GEN_END, gen);
        stream_out_raw(out_stream, tag_word, 0);

        stream_out_float(out_stream, 0.0f, TAG_DEBUG_BEST_END, 0);

        // ----------------------------------------------------
		// 🔥 STREAM BEST FITNESS
		// ----------------------------------------------------
		ap_uint<64> best_word = 0;

		ap_uint<32> best_bits = *((ap_uint<32>*)&gen_best_cost);
		best_word.range(31, 0) = best_bits;
		best_word.range(55, 46) = (ap_uint<10>)gen;
		best_word.range(63, 56) = TAG_BEST_INDIVIDUAL_COST;

		stream_out_raw(out_stream, best_word, 0);

		stream_out_float(out_stream, 0.0f, TAG_DEBUG_BEST_END, 0);
    }

    CLEAR_STREAM_LOOP: for (int i = 0; i < 8; i++) {
		stream_out_float( out_stream, 0.0f, TAG_CLEAR_STREAM, 0);
	}

	stream_out_float(out_stream, 0.0f, TAG_DEBUG_AXILITE_SIGNAL_START, 0);

	// ------------------------------------------------------------
	// Corrected Call: Matches the 20 parameters in stream_data_out.h
	// ------------------------------------------------------------
	stream_axilite_signals(
		out_stream,                  // 1. stream
		start_x_final,               // 2. floats...
		start_y_final,               // 3.
		target_x_final,              // 4.
		target_y_final,              // 5.

		beta_min,
		beta_max,
		pCR,

		population_size,             // 10. unsigned ints...
		num_generations,             // 11.
		num_dimensions,              // 12.

		num_gen_seeds,                   // 14.
		num_pop_seeds,                   // 14.
		max_waypoints_per_dim,       // 15.

		num_chaos_loaded_index,      // 16. loaded indices...
		num_gen_seeds_loaded_index,      // 17.
		num_pop_seeds_loaded_index,      // 17.
		num_dimensions_loaded_index, // 18.
		num_waypoints_loaded_index,  // 19.

		words_per_pkt                // 20. final param
	);

	stream_out_float(out_stream, 0.0f, TAG_DEBUG_AXILITE_SIGNAL_END, 0);

    stream_out_float(out_stream, 0.0f, TAG_PADDING, 1);
}
