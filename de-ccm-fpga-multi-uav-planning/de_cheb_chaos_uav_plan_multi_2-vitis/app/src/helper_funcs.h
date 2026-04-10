//  xaxidma_example_sg_poll/src/helper_funcs.h
#ifndef HELPER_FUNCS_H
#define HELPER_FUNCS_H

#include <xil_types.h>
#include <xil_printf.h>
#include <math.h>

#include "debug_tag.h"

const char* get_tag_name(u8 tag);
void print_connectivity_binary(uint32_t conn);
void decode_neighbor_found_packet(u64 raw);
u32 get_time_seed();
double compute_T0_equivalent(double cpu_timer_frequency);
uint64_t read_cpu_counter();

#endif  //  HELPER_FUNCS_H