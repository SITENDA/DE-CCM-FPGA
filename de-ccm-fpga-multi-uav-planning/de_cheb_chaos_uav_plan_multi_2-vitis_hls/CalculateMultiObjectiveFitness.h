#ifndef CALCULATE_MULTI_OBJECTIVE_DISTANCE_H
#define CALCULATE_MULTI_OBJECTIVE_DISTANCE_H

#include "de_cheb_chaos_uav_plan.h"
#include "env_memory.h"

float CalculateMultiObjectiveFitness_HLS(
    IndividualPath &indPathLocId,
    unsigned int num_dimensions,
    float start_x_final,
    float start_y_final,
    float target_x_final,
    float target_y_final);

#endif	//	CALCULATE_MULTI_OBJECTIVE_DISTANCE_H


