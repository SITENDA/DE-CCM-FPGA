#ifndef RANDOM_SEQUENCE_GENERATOR
#define RANDOM_SEQUENCE_GENERATOR

#include "de_cheb_chaos_uav_plan.h"
#include "env_memory.h"

Seed random_gen(Seed *seed_state);
unsigned int random_inter(Seed seed, ap_uint<1> load);

void Rand_Seq_Integer(
		unsigned int Rand_Seq[MAX_POP_SIZE],
		unsigned int population_size,
		Seed *local_seed);

LocalId PickRandomBit_NoLoop(ConnMask mask, Seed seed, ap_uint<8> dim_count);

ap_uint<5> PickRandomIndex(
    DimensionId d_id,
    LocalId l_id,
    ConnCount count,
    Seed seed,
    ap_uint<8> dim_count
);

float chaos_rand(float x, unsigned int salt);

#endif	//	RANDOM_SEQUENCE_GENERATOR
