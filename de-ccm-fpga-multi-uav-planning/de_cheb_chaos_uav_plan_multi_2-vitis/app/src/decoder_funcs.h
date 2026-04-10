//  decoder_funcs.h
#ifndef DECODER_FUNCS_H
#define DECODER_FUNCS_H

#include <xil_types.h>
#include <xil_printf.h>

#include "packet_definitions.h"
#include "helper_funcs.h"
#include "printers.h"

void decode_population_info_packet(u64 raw);
void decode_single_float_packet(u64 raw, u8 tag);
void decode_best_cost_packet(u64 raw);
void decode_best_gene_packet(u64 raw);
void decode_packed_individual(u64 packed_words[10], u16 gen_id, int num_dimensions);
void build_dimension_offsets(unsigned int num_dimensions);
float compute_path_distance(uint8_t genes[], int num_dimensions);
void log_generation_to_file(u16 gen_id,
                           uint8_t genes[],
                           int num_dimensions,
                           float distance,
                           int population_size);
float q12_4_to_float(uint16_t val);

#endif  //  DECODER_FUNCS_H