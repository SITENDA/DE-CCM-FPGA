#ifndef ENV_MEMORY_H
#define ENV_MEMORY_H

#include "de_cheb_chaos_uav_plan.h"

/**********************************************************************
 * HEADER DECLARATIONS - Global internal memories
 **********************************************************************/



extern Dimension				dimensions						[MAX_DIMENSIONS];

extern ChaosWord 				chaos_seq						[MAX_GENERATIONS];

extern Seed 					gen_seeds						[MAX_GENERATIONS];
extern Seed 					pop_seeds						[MAX_POP_SIZE];

extern IndividualPath			parent_pop_local_ids			[MAX_POP_SIZE];
extern IndividualFitness		parent_pop_fitness				[MAX_POP_SIZE];

extern IndividualPath			mutant_pop_local_ids			[MAX_POP_SIZE];
extern IndividualFitness		mutant_pop_fitness				[MAX_POP_SIZE];

extern IndividualPath			trial_pop_local_ids				[MAX_POP_SIZE];
extern IndividualFitness		trial_pop_fitness				[MAX_POP_SIZE];

// ===============================
// BEST TRACKING MEMORY
// ===============================
extern IndividualPath 			best_individual_per_gen			[MAX_GENERATIONS];
extern IndividualFitness 		best_cost_per_gen				[MAX_GENERATIONS];

// GLOBAL BEST
extern IndividualPath 			global_best_individual;
extern IndividualFitness 		global_best_cost;

extern WaypointCoords			wp_coords						[MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern WaypointMeta				wp_meta							[MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnCount 				forward_conn_count				[MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnCount 				backward_conn_count				[MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnMask					forward_conn_mask				[MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnMask					backward_conn_mask				[MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];

// --- FORWARD Connectivity Index Memories ---
extern ConnIndex    			forward_conn_index_0             [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_1             [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_2             [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_3             [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_4             [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_5             [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_6             [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_7             [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_8             [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_9             [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_10            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_11            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_12            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_13            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_14            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_15            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_16            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_17            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_18            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_19            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_20            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_21            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_22            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_23            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_24            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_25            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_26            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_27            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_28            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_29            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_30            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			forward_conn_index_31            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];

// --- BACKWARD Connectivity Index Memories ---
extern ConnIndex    			backward_conn_index_0            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_1            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_2            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_3            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_4            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_5            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_6            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_7            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_8            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_9            [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_10           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_11           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_12           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_13           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_14           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_15           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_16           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_17           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_18           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_19           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_20           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_21           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_22           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_23           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_24           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_25           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_26           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_27           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_28           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_29           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_30           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];
extern ConnIndex    			backward_conn_index_31           [MAX_DIMENSIONS]					[MAX_POINTS_PER_DIM];

#endif
