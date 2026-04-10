#include "bind_memories.h"

void bind_memories()
{
	// -------------------------------------------------------------------------
	// 1. COORDINATES: Fitness & Repair (Heavy Math)
	// -------------------------------------------------------------------------
	// Use cyclic partitioning because Fitness functions often process
	// multiple hops/points in a pipeline.

	// --- Waypoint Coordinates (2D: [Dim][Loc]) ---
	#pragma HLS bind_storage variable=wp_coords type=RAM_T2P impl=BRAM
	// Partitioning dim=2 allows simultaneous access to different locations within a dimension
	#pragma HLS ARRAY_PARTITION variable=wp_coords cyclic factor=2 dim=2


	#pragma HLS bind_storage variable=wp_meta type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=wp_meta cyclic factor=2

	#pragma HLS bind_storage variable=forward_conn_count type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_count cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_count type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_count cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_mask type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_mask cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_mask type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_mask cyclic factor=2 dim=2

	//------------------------------------------------------------------------------------------------------
	// ---------------	FORWARD CONNECTIVITY INDEX PRAGMAS ---
	//------------------------------------------------------------------------------------------------------
	#pragma HLS bind_storage variable=forward_conn_index_0 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_0 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_1 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_1 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_2 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_2 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_3 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_3 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_4 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_4 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_5 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_5 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_6 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_6 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_7 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_7 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_8 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_8 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_9 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_9 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_10 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_10 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_11 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_11 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_12 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_12 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_13 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_13 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_14 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_14 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_15 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_15 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_16 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_16 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_17 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_17 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_18 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_18 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_19 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_19 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_20 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_20 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_21 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_21 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_22 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_22 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_23 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_23 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_24 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_24 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_25 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_25 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_26 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_26 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_27 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_27 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_28 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_28 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_29 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_29 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_30 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_30 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=forward_conn_index_31 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=forward_conn_index_31 cyclic factor=2 dim=2

	//------------------------------------------------------------------------------------------------------
	// ---------------	BACKWARD CONNECTIVITY INDEX PRAGMAS ---
	//------------------------------------------------------------------------------------------------------
	#pragma HLS bind_storage variable=backward_conn_index_0 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_0 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_1 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_1 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_2 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_2 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_3 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_3 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_4 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_4 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_5 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_5 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_6 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_6 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_7 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_7 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_8 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_8 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_9 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_9 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_10 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_10 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_11 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_11 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_12 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_12 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_13 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_13 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_14 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_14 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_15 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_15 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_16 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_16 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_17 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_17 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_18 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_18 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_19 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_19 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_20 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_20 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_21 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_21 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_22 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_22 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_23 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_23 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_24 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_24 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_25 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_25 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_26 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_26 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_27 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_27 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_28 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_28 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_29 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_29 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_30 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_30 cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=backward_conn_index_31 type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=backward_conn_index_31 cyclic factor=2 dim=2

	//	---------------------------------------------------------------------------------------------------------

	#pragma HLS bind_storage variable=dimensions type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=dimensions cyclic factor=2

	#pragma HLS bind_storage variable=chaos_seq type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=chaos_seq cyclic factor=2

	#pragma HLS bind_storage variable=gen_seeds type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=gen_seeds cyclic factor=2

	#pragma HLS bind_storage variable=pop_seeds type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=pop_seeds cyclic factor=2

	// --- Population Paths (2D: [Individual][Gene/Hop]) ---
	// IMPORTANT: Partitioning dim=2 allows CalculateFitness to read multiple genes rom the SAME individual path in one cycle.
	#pragma HLS bind_storage variable=parent_pop_local_ids type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=parent_pop_local_ids cyclic factor=2 dim=2

	// --- Fitness Arrays (1D) ---
	#pragma HLS bind_storage variable=parent_pop_fitness type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=parent_pop_fitness cyclic factor=2 dim=1

	#pragma HLS bind_storage variable=mutant_pop_local_ids type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=mutant_pop_local_ids cyclic factor=2 dim=2

	#pragma HLS bind_storage variable=mutant_pop_fitness type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=mutant_pop_fitness cyclic factor=2

	#pragma HLS bind_storage variable=trial_pop_local_ids type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=trial_pop_local_ids cyclic factor=2

	#pragma HLS bind_storage variable=trial_pop_fitness type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=trial_pop_fitness cyclic factor=2

	#pragma HLS bind_storage variable=best_individual_per_gen type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=best_individual_per_gen cyclic factor=2

	#pragma HLS bind_storage variable=best_cost_per_gen type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=best_cost_per_gen cyclic factor=2

	#pragma HLS bind_storage variable=global_best_individual type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=global_best_individual cyclic factor=2

	#pragma HLS bind_storage variable=global_best_cost type=RAM_T2P impl=BRAM
	#pragma HLS ARRAY_PARTITION variable=global_best_cost cyclic factor=2

}
