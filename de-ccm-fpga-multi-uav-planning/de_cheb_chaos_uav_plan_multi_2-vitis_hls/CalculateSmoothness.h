#ifndef CALCULATE_SMOOTHNESS_H
#define CALCULATE_SMOOTHNESS_H

#include "de_cheb_chaos_uav_plan.h"
#include "env_memory.h"

float CalculateSmoothness_HLS(
    IndividualPath &indPathLocId,
    unsigned int num_dimensions,
    float start_x_final,
    float start_y_final,
    float target_x_final,
    float target_y_final);

#endif	//	CALCULATE_SMOOTHNESS_H
