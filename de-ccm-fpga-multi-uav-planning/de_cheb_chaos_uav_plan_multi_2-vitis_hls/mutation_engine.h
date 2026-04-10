#ifndef MUTATION_ENGINE_H
#define MUTATION_ENGINE_H

#include "de_cheb_chaos_uav_plan.h"
#include "env_memory.h"
#include "CalculateFitness.h"
#include "random_sequence_generator.h"

LocalId mutate_gene_de_chaos(
    ap_uint<8> d,
    LocalId prev_loc,
    LocalId next_loc,
    LocalId a_loc,
    LocalId b_loc,
    LocalId c_loc,
    float beta
);

#endif	//	MUTATION_ENGINE_H
