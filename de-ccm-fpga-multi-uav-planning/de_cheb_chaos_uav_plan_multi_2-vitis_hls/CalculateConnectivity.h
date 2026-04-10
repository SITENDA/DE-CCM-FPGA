#ifndef	CALCULATE_CONNECTIVITY_H
#define	CALCULATE_CONNECTIVITY_H

#include "de_cheb_chaos_uav_plan.h"
#include "env_memory.h"

float CalculateConnectivity_HLS(
    IndividualPath &indPathLocId,
    unsigned int num_dimensions);

#endif	//	CALCULATE_CONNECTIVITY_H
