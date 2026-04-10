#ifndef	INITIALIZE_POPULATION_H
#define	INITIALIZE_POPULATION_H

#include "GenerateIndividual.h"
#include "env_memory.h"
#include "CalculateMultiObjectiveFitness.h"

void initialize_population(
		unsigned int population_size,
		unsigned int num_dimensions,
		float start_x_final,
		float start_y_final,
		float target_x_final,
		float target_y_final
			);

#endif	//	INITIALIZE_POPULATION_H
