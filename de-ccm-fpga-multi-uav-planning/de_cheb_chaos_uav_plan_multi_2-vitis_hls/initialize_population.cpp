#include "initialize_population.h"

void initialize_population(
		unsigned int population_size,
		unsigned int num_dimensions,
		float start_x_final,
		float start_y_final,
		float target_x_final,
		float target_y_final
			)
{
	// Use the run_seed provided via AXI Lite as the starting point
		GENERATE_POPULATION:
		for (unsigned int p = 0; p < population_size; p++) {
			GenerateIndividual_HLS(p, num_dimensions, pop_seeds[p]);

			// Calculate and store fitness immediately after generation
			parent_pop_fitness[p] = CalculateMultiObjectiveFitness_HLS(
					parent_pop_local_ids[p],
					num_dimensions,
					start_x_final,
	                start_y_final,
	                target_x_final,
	                target_y_final
	            );
		}
}


