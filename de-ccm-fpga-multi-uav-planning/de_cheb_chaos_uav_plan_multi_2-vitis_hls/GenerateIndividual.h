#ifndef	GENERATE_INDIVIDUAL_H
#define GENERATE_INDIVIDUAL_H

#include "de_cheb_chaos_uav_plan.h"
#include "env_memory.h"
#include "random_sequence_generator.h"

void GenerateIndividual_HLS(
		unsigned int ind_id,
		unsigned int num_dimensions,
		Seed &seed);

#endif	//	GENERATE_INDIVIDUAL_H
