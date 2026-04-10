#ifndef LOAD_ENVIRONMENT_FROM_STREAM_H
#define	LOAD_ENVIRONMENT_FROM_STREAM_H

#include <hls_stream.h>

#include "de_cheb_chaos_uav_plan.h"
#include "env_memory.h"

void load_environment_from_stream(
    hls::stream<AXI_VAL_128> &init_stream,
	unsigned int  num_generations,
	unsigned int  num_dimensions,
	unsigned int num_gen_seeds,
	unsigned int num_pop_seeds,
    unsigned int words_per_pkt,
    unsigned int &num_chaos_loaded_index,
	unsigned int &num_gen_seeds_loaded_index,
	unsigned int &num_pop_seeds_loaded_index,
    unsigned int &num_dimensions_loaded_index,
    unsigned int &num_waypoints_loaded_index,
    unsigned int &words_received
);

#endif	//	LOAD_ENVIRONMENT_FROM_STREAM_H
