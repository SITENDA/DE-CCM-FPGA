#ifndef CALCULATE_FITNESS_H
#define	CALCULATE_FITNESS_H

#include "de_cheb_chaos_uav_plan.h"
#include "env_memory.h"

float CalculateFitness_HLS(
    IndividualPath &indPathLocId,
    unsigned int num_dimensions,
    float start_x_final,
    float start_y_final,
    float target_x_final,
    float target_y_final
);

#endif //	CALCULATE_FITNESS_H
