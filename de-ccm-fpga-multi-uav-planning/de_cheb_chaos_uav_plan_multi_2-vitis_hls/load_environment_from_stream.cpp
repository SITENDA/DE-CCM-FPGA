#include "load_environment_from_stream.h"
#include "debug_tag.h"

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
)
{
#pragma HLS INLINE off

	// Persistent storage for the 3-packet waypoint assembly
	static WaypointCoords temp_coords;
	static WaypointConnIndices temp_fwd_indices;
	static WaypointConnIndices temp_back_indices;
	static ap_uint<8> temp_fwd_count;
	static ap_uint<8> temp_back_count;
	static ConnMask temp_fwd_mask;
	static ConnMask temp_back_mask;

	CLEAR_DIMENSIONS: for (int i = 0; i < MAX_DIMENSIONS; i++) {
		#pragma HLS UNROLL
			dimensions[i].id = 0;
			dimensions[i].count = 0;
		}

BRAM_INITIALIZATION:
while (words_received < words_per_pkt) {
//	#pragma HLS PIPELINE II=1


		if (!init_stream.empty()) {

			AXI_VAL_128 pkt = init_stream.read();
			ap_uint<128> word = pkt.data;
			ap_uint<4> tag = word.range(127,124);

			words_received++;

			switch(tag)
			{
			// =====================================================
			// CHAOS SEQUENCE INITIALIZATION
			// =====================================================
			case TAG_CHAOS_IN:
			{
				if (num_chaos_loaded_index < num_generations)
				{
					ap_uint<64> chaos_bits = word.range(63,0);

					chaos_seq[num_chaos_loaded_index] = chaos_bits;

					num_chaos_loaded_index++;

				}

				break;
			}

			// =====================================================
			// GEN SEEDS INITIALIZATION
			// =====================================================
			case TAG_GEN_SEED_IN:
			{
				if (num_gen_seeds_loaded_index < num_gen_seeds) {
					Seed seed_val = word.range(31,0);
					gen_seeds[num_gen_seeds_loaded_index] = seed_val;
					num_gen_seeds_loaded_index++;
				}
				break;
			}

			// =====================================================
			// POP SEEDS INITIALIZATION
			// =====================================================
			case TAG_POP_SEED_IN:
			{
				if (num_pop_seeds_loaded_index < num_pop_seeds) {
					Seed seed_val = word.range(31,0);
					pop_seeds[num_pop_seeds_loaded_index] = seed_val;
					num_pop_seeds_loaded_index++;
				}
				break;
			}

			// =====================================================
			// DIMENSIONS INITIALIZATION (Parallel BRAMs)
			// =====================================================
			case TAG_DIMENSIONS_IN:
			{
				if (num_dimensions_loaded_index < num_dimensions) {

					ap_uint<16> dim_raw = word.range(15, 0);

					dimensions[num_dimensions_loaded_index].id    = dim_raw.range(7,0);
					dimensions[num_dimensions_loaded_index].count = dim_raw.range(15,8);

					num_dimensions_loaded_index++;
				}
				break;
			}

			// =====================================================
			// WAYPOINTS INITIALIZATION (Slicing into 32 Parallel BRAMs)
			// =====================================================
			// PACKET 1: Meta, Coords, and Fwd Part 1 (76 bits)
			case TAG_WAYPOINT_PKT_1_IN: {
				temp_fwd_count = word.range(7, 0);
				temp_back_count = word.range(15, 8);
				temp_coords = word.range(47, 16);
				temp_fwd_indices.range(75, 0) = word.range(123, 48);
				break;
			}

			// PACKET 2: Fwd Part 2 (84 bits) and Back Part 1 (40 bits)
			case TAG_WAYPOINT_PKT_2_IN: {
				temp_fwd_indices.range(159, 76) = word.range(83, 0);
				temp_back_indices.range(39, 0) = word.range(123, 84);
				break;
			}

			// PACKET 3: Back Part 2 (120 bits) -> FINAL WRITE TO 64+ BRAMs
			case TAG_WAYPOINT_PKT_3_IN: {
				temp_back_indices.range(159, 40) = word.range(119, 0);

				// Map linear index to 2D BRAM
				ap_uint<32> linear_idx = num_waypoints_loaded_index;
				ap_uint<16> d_id = linear_idx / MAX_POINTS_PER_DIM;
				ap_uint<16> l_id = linear_idx % MAX_POINTS_PER_DIM;

				if (d_id < MAX_DIMENSIONS && l_id < MAX_POINTS_PER_DIM) {
					// 1. Basic Metadata/Coords
					wp_coords[d_id][l_id]            = temp_coords;
					forward_conn_count[d_id][l_id]   = (ConnCount)temp_fwd_count;
					backward_conn_count[d_id][l_id]  = (ConnCount)temp_back_count;

					// 2. Parallel Write to Forward Connectivity BRAMs (Indices 0-31)
					// HLS will unroll this loop and perform 32 parallel writes
					for(int i = 0; i < 32; i++) {
						#pragma HLS UNROLL
						ap_uint<5> val = temp_fwd_indices.range(i*5 + 4, i*5);
						switch(i) {
							case 0:  forward_conn_index_0[d_id][l_id]  = val; break;
							case 1:  forward_conn_index_1[d_id][l_id]  = val; break;
							case 2:  forward_conn_index_2[d_id][l_id]  = val; break;
							case 3:  forward_conn_index_3[d_id][l_id]  = val; break;
							case 4:  forward_conn_index_4[d_id][l_id]  = val; break;
							case 5:  forward_conn_index_5[d_id][l_id]  = val; break;
							case 6:  forward_conn_index_6[d_id][l_id]  = val; break;
							case 7:  forward_conn_index_7[d_id][l_id]  = val; break;
							case 8:  forward_conn_index_8[d_id][l_id]  = val; break;
							case 9:  forward_conn_index_9[d_id][l_id]  = val; break;
							case 10: forward_conn_index_10[d_id][l_id] = val; break;
							case 11: forward_conn_index_11[d_id][l_id] = val; break;
							case 12: forward_conn_index_12[d_id][l_id] = val; break;
							case 13: forward_conn_index_13[d_id][l_id] = val; break;
							case 14: forward_conn_index_14[d_id][l_id] = val; break;
							case 15: forward_conn_index_15[d_id][l_id] = val; break;
							case 16: forward_conn_index_16[d_id][l_id] = val; break;
							case 17: forward_conn_index_17[d_id][l_id] = val; break;
							case 18: forward_conn_index_18[d_id][l_id] = val; break;
							case 19: forward_conn_index_19[d_id][l_id] = val; break;
							case 20: forward_conn_index_20[d_id][l_id] = val; break;
							case 21: forward_conn_index_21[d_id][l_id] = val; break;
							case 22: forward_conn_index_22[d_id][l_id] = val; break;
							case 23: forward_conn_index_23[d_id][l_id] = val; break;
							case 24: forward_conn_index_24[d_id][l_id] = val; break;
							case 25: forward_conn_index_25[d_id][l_id] = val; break;
							case 26: forward_conn_index_26[d_id][l_id] = val; break;
							case 27: forward_conn_index_27[d_id][l_id] = val; break;
							case 28: forward_conn_index_28[d_id][l_id] = val; break;
							case 29: forward_conn_index_29[d_id][l_id] = val; break;
							case 30: forward_conn_index_30[d_id][l_id] = val; break;
							case 31: forward_conn_index_31[d_id][l_id] = val; break;
						}
					}

					// 3. Parallel Write to Backward Connectivity BRAMs (Indices 0-31)
					for(int i = 0; i < 32; i++) {
						#pragma HLS UNROLL
						ap_uint<5> val = temp_back_indices.range(i*5 + 4, i*5);
						switch(i) {
							case 0:  backward_conn_index_0[d_id][l_id]  = val; break;
							case 1:  backward_conn_index_1[d_id][l_id]  = val; break;
							case 2:  backward_conn_index_2[d_id][l_id]  = val; break;
							case 3:  backward_conn_index_3[d_id][l_id]  = val; break;
							case 4:  backward_conn_index_4[d_id][l_id]  = val; break;
							case 5:  backward_conn_index_5[d_id][l_id]  = val; break;
							case 6:  backward_conn_index_6[d_id][l_id]  = val; break;
							case 7:  backward_conn_index_7[d_id][l_id]  = val; break;
							case 8:  backward_conn_index_8[d_id][l_id]  = val; break;
							case 9:  backward_conn_index_9[d_id][l_id]  = val; break;
							case 10: backward_conn_index_10[d_id][l_id] = val; break;
							case 11: backward_conn_index_11[d_id][l_id] = val; break;
							case 12: backward_conn_index_12[d_id][l_id] = val; break;
							case 13: backward_conn_index_13[d_id][l_id] = val; break;
							case 14: backward_conn_index_14[d_id][l_id] = val; break;
							case 15: backward_conn_index_15[d_id][l_id] = val; break;
							case 16: backward_conn_index_16[d_id][l_id] = val; break;
							case 17: backward_conn_index_17[d_id][l_id] = val; break;
							case 18: backward_conn_index_18[d_id][l_id] = val; break;
							case 19: backward_conn_index_19[d_id][l_id] = val; break;
							case 20: backward_conn_index_20[d_id][l_id] = val; break;
							case 21: backward_conn_index_21[d_id][l_id] = val; break;
							case 22: backward_conn_index_22[d_id][l_id] = val; break;
							case 23: backward_conn_index_23[d_id][l_id] = val; break;
							case 24: backward_conn_index_24[d_id][l_id] = val; break;
							case 25: backward_conn_index_25[d_id][l_id] = val; break;
							case 26: backward_conn_index_26[d_id][l_id] = val; break;
							case 27: backward_conn_index_27[d_id][l_id] = val; break;
							case 28: backward_conn_index_28[d_id][l_id] = val; break;
							case 29: backward_conn_index_29[d_id][l_id] = val; break;
							case 30: backward_conn_index_30[d_id][l_id] = val; break;
							case 31: backward_conn_index_31[d_id][l_id] = val; break;
						}
					}
				}
				num_waypoints_loaded_index++;
				break;
			}

			case TAG_WAYPOINT_PKT_4_IN: {

			    // Extract masks
			    temp_fwd_mask  = word.range(31, 0);
			    temp_back_mask = word.range(63, 32);

			    // Map linear index to 2D BRAM
			    ap_uint<32> linear_idx = num_waypoints_loaded_index - 1;
			    // IMPORTANT: -1 because PKT3 already incremented it

			    ap_uint<16> d_id = linear_idx / MAX_POINTS_PER_DIM;
			    ap_uint<16> l_id = linear_idx % MAX_POINTS_PER_DIM;

			    if (d_id < MAX_DIMENSIONS && l_id < MAX_POINTS_PER_DIM) {

			        // Write masks to BRAM
			        forward_conn_mask[d_id][l_id]  = temp_fwd_mask;
			        backward_conn_mask[d_id][l_id] = temp_back_mask;
			    }

			    break;
			}

			default:
				break;
			}
		}
	}
}
