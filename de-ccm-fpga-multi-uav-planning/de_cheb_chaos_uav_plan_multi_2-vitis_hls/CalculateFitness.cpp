#include "CalculateFitness.h"

float CalculateFitness_HLS(
    IndividualPath &indPathLocId,
    unsigned int num_dimensions,
    float start_x_final,
    float start_y_final,
    float target_x_final,
    float target_y_final)
{
#pragma HLS INLINE off

    // Total segments:
    // 1) start -> first waypoint
    // 2) waypoint-to-waypoint internal segments = num_dimensions - 1
    // 3) last waypoint -> target
    const int MAX_SEGMENTS = MAX_DIMENSIONS + 1;

    float segment_costs[MAX_SEGMENTS];
#pragma HLS ARRAY_PARTITION variable=segment_costs cyclic factor=8 dim=1

    float reduce_buf[256];
#pragma HLS ARRAY_PARTITION variable=reduce_buf complete dim=1

    // ------------------------------------------------------------
    // Phase 0: initialize buffers
    // ------------------------------------------------------------
    INIT_SEGMENTS:
    for (int k = 0; k < MAX_SEGMENTS; k++) {
#pragma HLS PIPELINE II=1
        segment_costs[k] = 0.0f;
    }

    INIT_REDUCE:
    for (int k = 0; k < 256; k++) {
#pragma HLS UNROLL
        reduce_buf[k] = 0.0f;
    }

    // ------------------------------------------------------------
    // Guard: no dimensions
    // ------------------------------------------------------------
    if (num_dimensions == 0) {
        float dx = target_x_final - start_x_final;
        float dy = target_y_final - start_y_final;
        return dx * dx + dy * dy;
    }

    // ------------------------------------------------------------
    // Phase 1A: start -> first waypoint
    // ------------------------------------------------------------
    {
        DimensionId dim0 = (DimensionId)0;
        LocalId loc0 = indPathLocId[0];

        ap_uint<8> dim0_count = dimensions[dim0].count;

        if (dim0_count != 0) {
            if (loc0 >= dim0_count) {
                loc0 = loc0 % dim0_count;
            }

            WaypointCoords wp0_coords = wp_coords[dim0][loc0];

            coord16_t x0_fixed = wp0_coords.range(15, 0);
            coord16_t y0_fixed = wp0_coords.range(31, 16);

            float x0 = (float)x0_fixed * 0.0625f;
            float y0 = (float)y0_fixed * 0.0625f;

            float dx = x0 - start_x_final;
            float dy = y0 - start_y_final;

            segment_costs[0] = dx * dx + dy * dy;
        }
    }

    // ------------------------------------------------------------
    // Phase 1B: internal waypoint-to-waypoint segments
    // Stored from segment_costs[1] onward
    // ------------------------------------------------------------
    SEGMENT_LOOP:
    for (int k = 0; k < MAX_DIMENSIONS - 1; k++) {
#pragma HLS PIPELINE II=1

        if (k >= (int)(num_dimensions - 1)) {
            segment_costs[k + 1] = 0.0f;
            continue;
        }

        DimensionId dim_curr = (DimensionId)k;
        DimensionId dim_next = (DimensionId)(k + 1);

        LocalId loc_curr = indPathLocId[k];
        LocalId loc_next = indPathLocId[k + 1];

        ap_uint<8> curr_dim_count = dimensions[dim_curr].count;
        ap_uint<8> next_dim_count = dimensions[dim_next].count;

        if (curr_dim_count == 0 || next_dim_count == 0) {
            segment_costs[k + 1] = 0.0f;
            continue;
        }

        if (loc_curr >= curr_dim_count) {
            loc_curr = loc_curr % curr_dim_count;
        }

        if (loc_next >= next_dim_count) {
            loc_next = loc_next % next_dim_count;
        }

        WaypointCoords wp_curr_coords = wp_coords[dim_curr][loc_curr];
        WaypointCoords wp_next_coords = wp_coords[dim_next][loc_next];

        coord16_t x_curr = wp_curr_coords.range(15, 0);
        coord16_t y_curr = wp_curr_coords.range(31, 16);
        coord16_t x_next = wp_next_coords.range(15, 0);
        coord16_t y_next = wp_next_coords.range(31, 16);

        delta17_t dx_fixed = (delta17_t)x_next - (delta17_t)x_curr;
        delta17_t dy_fixed = (delta17_t)y_next - (delta17_t)y_curr;

        float dx = (float)dx_fixed * 0.0625f;
        float dy = (float)dy_fixed * 0.0625f;

        segment_costs[k + 1] = dx * dx + dy * dy;
    }

    // ------------------------------------------------------------
    // Phase 1C: last waypoint -> target
    // Store at segment_costs[num_dimensions]
    // ------------------------------------------------------------
    {
        DimensionId dim_last = (DimensionId)(num_dimensions - 1);
        LocalId loc_last = indPathLocId[num_dimensions - 1];

        ap_uint<8> last_dim_count = dimensions[dim_last].count;

        if (last_dim_count != 0) {
            if (loc_last >= last_dim_count) {
                loc_last = loc_last % last_dim_count;
            }

            WaypointCoords wp_last_coords = wp_coords[dim_last][loc_last];

            coord16_t x_last_fixed = wp_last_coords.range(15, 0);
            coord16_t y_last_fixed = wp_last_coords.range(31, 16);

            float x_last = (float)x_last_fixed * 0.0625f;
            float y_last = (float)y_last_fixed * 0.0625f;

            float dx = target_x_final - x_last;
            float dy = target_y_final - y_last;

            segment_costs[num_dimensions] = dx * dx + dy * dy;
        }
    }

    // ------------------------------------------------------------
    // Phase 2: copy into padded reduction buffer
    // ------------------------------------------------------------
    COPY_TO_REDUCE:
    for (int k = 0; k < MAX_SEGMENTS; k++) {
#pragma HLS PIPELINE II=1
        reduce_buf[k] = segment_costs[k];
    }

    // ------------------------------------------------------------
    // Phase 3: tree reduction
    // Using 256 buffer for clean reduction
    // ------------------------------------------------------------
    REDUCE_128:
    for (int i = 0; i < 128; i++) {
#pragma HLS UNROLL
        reduce_buf[i] = reduce_buf[2 * i] + reduce_buf[2 * i + 1];
    }

    REDUCE_64:
    for (int i = 0; i < 64; i++) {
#pragma HLS UNROLL
        reduce_buf[i] = reduce_buf[2 * i] + reduce_buf[2 * i + 1];
    }

    REDUCE_32:
    for (int i = 0; i < 32; i++) {
#pragma HLS UNROLL
        reduce_buf[i] = reduce_buf[2 * i] + reduce_buf[2 * i + 1];
    }

    REDUCE_16:
    for (int i = 0; i < 16; i++) {
#pragma HLS UNROLL
        reduce_buf[i] = reduce_buf[2 * i] + reduce_buf[2 * i + 1];
    }

    REDUCE_8:
    for (int i = 0; i < 8; i++) {
#pragma HLS UNROLL
        reduce_buf[i] = reduce_buf[2 * i] + reduce_buf[2 * i + 1];
    }

    REDUCE_4:
    for (int i = 0; i < 4; i++) {
#pragma HLS UNROLL
        reduce_buf[i] = reduce_buf[2 * i] + reduce_buf[2 * i + 1];
    }

    REDUCE_2:
    for (int i = 0; i < 2; i++) {
#pragma HLS UNROLL
        reduce_buf[i] = reduce_buf[2 * i] + reduce_buf[2 * i + 1];
    }

    reduce_buf[0] = reduce_buf[0] + reduce_buf[1];

    return reduce_buf[0];
}
