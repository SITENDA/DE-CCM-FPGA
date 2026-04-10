//==========================================================================
//  File: de_cheb_chaos_fpga.cpp
//  Purpose:
//      - Implements Differential Evolution with Chebyshev-chaotic mutation
//      - Chebyshev-based anchor selection and mutation/crossover.
//==========================================================================

#include "de_cheb_chaos_fpga.h"
#include "de_chebyshev_chaos_hls_funcs.h"

void de_cheb_chaos_fpga(
    hls::stream<AXI_VAL> &out_stream,
    volatile float parent_pop[MAX_NPOP * MAX_NDIM],
    volatile float mutant_pop[MAX_NPOP * MAX_NDIM],
    volatile float trial_pop[MAX_NPOP * MAX_NDIM],
    volatile float parent_cost[MAX_NPOP],
    volatile float trial_cost[MAX_NPOP],
    volatile float lb[MAX_NDIM],
    volatile float ub[MAX_NDIM],
    volatile double chaos_seq[CHAOS_LENGTH],
    unsigned int num_dimensions,
    unsigned int population_size,
    unsigned int max_generations,
    unsigned int words_per_pkt,
    unsigned int run_seed,
    unsigned int func_id,
    float beta_min,
    float beta_max,
    float pCR)
{
#pragma HLS INTERFACE axis port = out_stream
#pragma HLS INTERFACE bram port = parent_pop depth = 2048
#pragma HLS INTERFACE bram port = mutant_pop depth = 2048
#pragma HLS INTERFACE bram port = trial_pop depth = 2048
#pragma HLS INTERFACE bram port = parent_cost depth = 64
#pragma HLS INTERFACE bram port = trial_cost depth = 64
#pragma HLS INTERFACE bram port = lb depth = 64
#pragma HLS INTERFACE bram port = ub depth = 64
#pragma HLS INTERFACE bram port = chaos_seq depth = 1024

#pragma HLS INTERFACE s_axilite port = num_dimensions      bundle = CTRL_BUS
#pragma HLS INTERFACE s_axilite port = population_size     bundle = CTRL_BUS
#pragma HLS INTERFACE s_axilite port = max_generations     bundle = CTRL_BUS
#pragma HLS INTERFACE s_axilite port = words_per_pkt       bundle = CTRL_BUS
#pragma HLS INTERFACE s_axilite port = beta_min            bundle = CTRL_BUS
#pragma HLS INTERFACE s_axilite port = beta_max            bundle = CTRL_BUS
#pragma HLS INTERFACE s_axilite port = pCR                 bundle = CTRL_BUS
#pragma HLS INTERFACE s_axilite port = run_seed            bundle = CTRL_BUS
#pragma HLS INTERFACE s_axilite port = func_id             bundle = CTRL_BUS
#pragma HLS INTERFACE s_axilite port = return              bundle = CTRL_BUS

    unsigned int pkt_counter = 0;

    // -----------------------------------------------------------------
    // Per-function state
    // -----------------------------------------------------------------
    float global_best_cost = 1e9f;
    float global_best_vec[MAX_NDIM];
#pragma HLS ARRAY_RESHAPE variable = global_best_vec dim = 2 type = block factor = 4

    float BestCost[MAX_GEN];
#pragma HLS ARRAY_RESHAPE variable = BestCost dim = 2 type = block factor = 4

    float parent_matrix[MAX_NPOP][MAX_NDIM];
#pragma HLS ARRAY_PARTITION variable = parent_matrix cyclic factor = 8 dim = 1

    float local_lb[MAX_NDIM];
    float local_ub[MAX_NDIM];
#pragma HLS ARRAY_RESHAPE variable = local_lb dim = 2 type = block factor = 4
#pragma HLS ARRAY_RESHAPE variable = local_ub dim = 2 type = block factor = 4

    // Bounds
    get_function_bounds(func_list[func_id], local_lb, local_ub, num_dimensions);

    // Seed mix
    unsigned int seed = run_seed ^ (func_id * 0x9E3779B9u);

    // Initialize population
    initialize_population(
        parent_matrix,
        (float *)parent_cost,
        global_best_cost,
        global_best_vec,
        local_lb,
        local_ub,
        num_dimensions,
        population_size,
        func_list[func_id],
        seed);

    // Copy initialized population to BRAM
init_writeback:
    for (unsigned int i = 0; i < population_size; i++) {
        for (unsigned int d = 0; d < num_dimensions; d++) {
#pragma HLS PIPELINE II = 1
            parent_pop[i * num_dimensions + d] = parent_matrix[i][d];
        }
    }

    // Save generation 0 best
    BestCost[0] = global_best_cost;

    // Emit initial best cost
    long long scaled_global_cost = (long long)(global_best_cost * COST_SCALE);
            debug_stream_scaled_cost_split(
                out_stream,
				scaled_global_cost,
				get_best_cost_tag(func_list[func_id]),
                0,
                &pkt_counter,
                words_per_pkt
            );

    // =========================
    // Main DE loop
    // =========================
GEN_LOOP:
    for (unsigned int gen = 1; gen < max_generations; gen++)
    {
#pragma HLS LOOP_TRIPCOUNT max = MAX_GEN

        float chaotic_a = (float)chaos_seq[gen];

        float gen_best_cost = 1e9f;
        int gen_best_idx = 0;

        // Generate permutation for b and c selection
        unsigned int rand_indices[MAX_NPOP];
#pragma HLS ARRAY_PARTITION variable = rand_indices cyclic factor = 8 dim = 1

        for (unsigned int t = 0; t < population_size; t++)
            rand_indices[t] = t;
        Rand_Seq_Integer(rand_indices, population_size);

        // ---------------------------
        // Chebyshev-based anchor selection
        // ---------------------------
        int idx_a = 0;
        float min_diff = 1e9f;

        for (unsigned int k = 0; k < population_size; k++)
        {
#pragma HLS PIPELINE II = 1
            float diff = hls::fabsf(chaotic_a - parent_cost[k]);
            if (diff < min_diff)
            {
                min_diff = diff;
                idx_a = (int)k;
            }
        }

        // ---------------------------
        // Population update loop
        // ---------------------------
    POP_LOOP:
        for (unsigned int i = 0; i < population_size; i++)
        {
#pragma HLS LOOP_TRIPCOUNT max = MAX_NPOP

            float chaos_local = chaos_rand(chaotic_a, (float)i);

            // b and c must be different from i and idx_a
            int b = -1, c = -1;
            for (unsigned int t = 0; t < population_size; t++)
            {
                int idx = rand_indices[t];
                if (idx != (int)i && idx != idx_a)
                {
                    if (b == -1) b = idx;
                    else { c = idx; break; }
                }
            }

            float beta = beta_min + chaos_local * (beta_max - beta_min);
            int j0 = (int)(chaos_rand(chaotic_a, (float)(i * 3.14f)) * num_dimensions) % num_dimensions;

            float trial_vec[MAX_NDIM];
#pragma HLS ARRAY_RESHAPE variable = trial_vec dim = 2 type = block factor = 4

            // Mutation + crossover
            for (unsigned int d = 0; d < num_dimensions; d++)
            {
#pragma HLS PIPELINE II = 1

                int idx_i = i * num_dimensions + d;
                int idxa = idx_a * num_dimensions + d;
                int idxb = b * num_dimensions + d;
                int idxc = c * num_dimensions + d;

                float y = parent_pop[idxa] + beta * (parent_pop[idxb] - parent_pop[idxc]);

                if (y < local_lb[d]) y = local_lb[d];
                if (y > local_ub[d]) y = local_ub[d];

                mutant_pop[idx_i] = y;

                float randv = chaos_rand(y, (float)d);
                float z = ((randv <= pCR) || (d == j0)) ? y : parent_pop[idx_i];

                if (z < local_lb[d]) z = local_lb[d];
                if (z > local_ub[d]) z = local_ub[d];

                trial_pop[idx_i] = z;
                trial_vec[d] = z;
            }

            // Cost evaluation
            float trial_cost_val =
                evalfunc(trial_vec, num_dimensions, func_list[func_id]);
            trial_cost[i] = trial_cost_val;

            // Selection
            if (trial_cost_val < parent_cost[i])
            {
                parent_cost[i] = trial_cost_val;
                for (unsigned int d = 0; d < num_dimensions; d++) {
#pragma HLS PIPELINE II = 1
                    parent_pop[i * num_dimensions + d] =
                        trial_pop[i * num_dimensions + d];
                }
            }

            // Track generation best
            if (parent_cost[i] < gen_best_cost)
            {
                gen_best_cost = parent_cost[i];
                gen_best_idx = i;
            }
        } // POP_LOOP

        // Update global best
        if (gen_best_cost < global_best_cost)
        {
            global_best_cost = gen_best_cost;
            for (unsigned int d = 0; d < num_dimensions; d++)
            {
#pragma HLS PIPELINE II = 1
                global_best_vec[d] =
                    parent_pop[gen_best_idx * num_dimensions + d];
            }
        }

        BestCost[gen] = global_best_cost;

        // Emit generation best
        long long scaled_cost = (long long)(gen_best_cost * COST_SCALE);
        debug_stream_scaled_cost_split(
            out_stream,
            scaled_cost,
            get_best_cost_tag(func_list[func_id]),
            gen,
            &pkt_counter,
            words_per_pkt
        );

    } // GEN_LOOP

    // Output final best vector
    for (unsigned int d = 0; d < num_dimensions; d++)
    {
#pragma HLS PIPELINE II = 1
    	debug_stream_float_packet(
    	    out_stream,
    	    global_best_vec[d],
    	    get_best_vector_tag(func_list[func_id]),
    	    GEN_NONE,
    	    &pkt_counter,
    	    words_per_pkt
    	);
    }

    long long scaled_final_cost = (long long)(global_best_cost * COST_SCALE);
	debug_stream_scaled_cost_split(
		out_stream,
		scaled_final_cost,
		get_final_cost_tag(func_list[func_id]),
		GEN_NONE,
		&pkt_counter,
		words_per_pkt
	);

    // Padding
    unsigned int output_words = pkt_counter;
    unsigned int remainder = output_words % words_per_pkt;
    unsigned int padding_needed = (remainder == 0) ? 0 : (words_per_pkt - remainder);

    for (unsigned int i = 0; i < padding_needed; i++) {
    	debug_stream_float_packet(out_stream, 0.0f, TAG_PADDING, GEN_NONE, &pkt_counter, words_per_pkt);
    }

}

