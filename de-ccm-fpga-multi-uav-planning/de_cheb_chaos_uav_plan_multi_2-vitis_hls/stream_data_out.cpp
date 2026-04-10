#include "stream_data_out.h"

// --------------------------------------------------------------------------
// Debug Stream Helpers (128-bit AXI Stream Version)
// --------------------------------------------------------------------------


// 2. Updated float packet helper
void stream_out_float(
    hls::stream<AXI_VAL> &out_stream,
    float value_a,
    DebugTag tag,
    bool is_final_word) // Pass this explicitly
{
    #pragma HLS INLINE
    ap_uint<64> word = 0;
    ap_uint<32> fbits_a = *((ap_uint<32>*)&value_a);
    word.range(31, 0) = fbits_a;
    word.range(63, 56) = (ap_uint<8>)tag;

    stream_out_raw(out_stream, word, is_final_word);
}


// 1. Modified helper: No longer handles TLAST
void stream_out_raw(
    hls::stream<AXI_VAL> &out_stream,
    ap_uint<64> data,
    bool last)
{
    #pragma HLS INLINE
    AXI_VAL pkt;
    pkt.data = data;
    pkt.keep = -1; // All bytes valid
    pkt.last = last;
    out_stream.write(pkt);
}



void pack_best_gene(
    ap_uint<64> &word,
    ap_uint<10> gen_id,
    ap_uint<7> individual_id,
    ap_uint<7> dim_id,
    ap_uint<5> local_id
) {
#pragma HLS INLINE

    word = 0;

    word.range(63,56) = TAG_BEST_INDIVIDUAL_GENE;
    word.range(55,46) = gen_id;
    word.range(45,39) = individual_id;
    word.range(38,32) = dim_id;
    word.range(31,27) = local_id;
}


// Function to stream AXI-Lite signals with start and end tags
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
	) {
    // Stream the start of AXI-Lite signals using AXI_VAL_128
	stream_out_float(out_stream, 0.0f, 							TAG_DEBUG_AXILITE_SIGNAL_START, 0);

    // Stream the AXI-Lite signals
	stream_out_float(out_stream, (float)start_x_final, 			TAG_START_X_FINAL, 0);
	stream_out_float(out_stream, (float)start_y_final, 			TAG_START_Y_FINAL, 0);
	stream_out_float(out_stream, (float)target_x_final, 		TAG_TARGET_X_FINAL, 0);
	stream_out_float(out_stream, (float)target_y_final, 		TAG_TARGET_Y_FINAL, 0);

	stream_out_float(out_stream, (float)beta_min,				TAG_BETA_MIN, 0);
	stream_out_float(out_stream, (float)beta_max,				TAG_BETA_MAX, 0);
	stream_out_float(out_stream, (float)pCR,					TAG_PCR, 0);

	stream_out_float(out_stream, (float)population_size, 		TAG_POPULATION_SIZE, 0);
	stream_out_float(out_stream, (float)num_generations, 		TAG_NUM_GENERATIONS, 0);

	stream_out_float(out_stream, (float)num_dimensions, 		TAG_NUM_DIMENSIONS, 0);

	stream_out_float(out_stream, (float)max_waypoints_per_dim, 	TAG_MAX_POINTS_PER_DIM, 0);

	stream_out_float(out_stream, (float)num_gen_seeds, 			TAG_NUM_GEN_SEEDS, 0);
	stream_out_float(out_stream, (float)num_pop_seeds, 			TAG_NUM_POP_SEEDS, 0);


	stream_out_float(out_stream, (float)words_per_pkt, 			TAG_WORDS_PER_PKT, 0);

	stream_out_float( out_stream, num_waypoints_loaded_index, 	TAG_NUM_WP_LOADED, 0);
	stream_out_float( out_stream, num_chaos_loaded_index, 		TAG_NUM_CHAOS_LOADED, 0);
	stream_out_float( out_stream, num_dimensions_loaded_index, 	TAG_NUM_DIMENSIONS_LOADED, 0);

	stream_out_float( out_stream, num_gen_seeds_loaded_index, 	TAG_NUM_GEN_SEEDS_LOADED, 0);
	stream_out_float( out_stream, num_pop_seeds_loaded_index, 	TAG_NUM_POP_SEEDS_LOADED, 0);


    // Stream the end of AXI-Lite signals using AXI_VAL_128
	stream_out_float(out_stream, 0.0f, 							TAG_DEBUG_AXILITE_SIGNAL_END, 0);
}


void pack_individual_bits(
    ap_uint<64> packed_words[10],
    IndividualPath individual,
    int num_dimensions
) {
#pragma HLS INLINE off

    #pragma HLS ARRAY_PARTITION variable=packed_words complete

    ap_uint<64> current_word = 0;
    int bit_pos = 0;
    int word_idx = 0;

PACK_LOOP:
    for (int d = 0; d < MAX_DIMENSIONS; d++) {
#pragma HLS PIPELINE II=1

        if (d >= num_dimensions) break;

        ap_uint<5> gene = individual[d];

        // Case 1: fits in current word
        if (bit_pos <= 59) {
            current_word.range(bit_pos + 4, bit_pos) = gene;
            bit_pos += 5;
        }
        else {
            // Split across boundary

            int bits_in_current = 64 - bit_pos;
            current_word.range(63, bit_pos) = gene.range(bits_in_current - 1, 0);

            packed_words[word_idx++] = current_word;

            current_word = 0;

            int remaining = 5 - bits_in_current;
            current_word.range(remaining - 1, 0) = gene.range(4, bits_in_current);

            bit_pos = remaining;
        }

        // If word filled exactly
        if (bit_pos == 64) {
            packed_words[word_idx++] = current_word;
            current_word = 0;
            bit_pos = 0;
        }
    }

    // Flush last word if needed
    if (bit_pos > 0) {
        packed_words[word_idx++] = current_word;
    }
}

void pack_tag_word(ap_uint<64> &word, DebugTag tag, ap_uint<10> gen_id) {
#pragma HLS INLINE

    word = 0;
    word.range(63,56) = tag;
    word.range(55,46) = gen_id;
}

