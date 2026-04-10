#ifndef STREAM_DATA_OUT_H
#define STREAM_DATA_OUT_H

#include "de_cheb_chaos_uav_plan.h"
#include "debug_tag.h"

void stream_out_raw(
    hls::stream<AXI_VAL> &out_stream,
    ap_uint<64> data,
    bool last);

void stream_out_float(
    hls::stream<AXI_VAL> &out_stream,
    float value_a,
    DebugTag tag,
    bool is_final_word);

void pack_best_gene(
    ap_uint<64> &word,
    ap_uint<10> gen_id,
    ap_uint<7> individual_id,
    ap_uint<7> dim_id,
    ap_uint<5> local_id
);

void stream_axilite_signals(
    hls::stream<AXI_VAL> &out_stream,
    // ===============================
    // CONSTANTS / PARAMETERS
    // ===============================
    float start_x_final,
    float start_y_final,
    float target_x_final,
    float target_y_final,

	coord16_t beta_min,
	coord16_t beta_max,
	coord16_t pCR,

    // Scalar parameters
	unsigned int population_size,
	unsigned int num_generations,

	unsigned int num_dimensions,

	unsigned int num_gen_seeds,
	unsigned int num_pop_seeds,

	unsigned int max_waypoints_per_dim,

	//	Count of loaded data
	unsigned int num_chaos_loaded_index,

	unsigned int num_gen_seeds_loaded_index,
	unsigned int num_pop_seeds_loaded_index,

	unsigned int num_dimensions_loaded_index,
	unsigned int num_waypoints_loaded_index,

	unsigned int words_per_pkt
	);

void pack_individual_bits(
    ap_uint<64> packed_words[10],
    IndividualPath individual,
    int num_dimensions
);

void pack_tag_word(ap_uint<64> &word, DebugTag tag, ap_uint<10> gen_id);

#endif	//	STREAM_DATA_OUT_H
