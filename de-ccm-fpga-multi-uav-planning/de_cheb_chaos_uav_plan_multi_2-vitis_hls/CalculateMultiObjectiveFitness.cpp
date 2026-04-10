#include "CalculateMultiObjectiveFitness.h"

float CalculateMultiObjectiveFitness_HLS(
    IndividualPath &indPathLocId,
    unsigned int num_dimensions,
    float start_x_final,
    float start_y_final,
    float target_x_final,
    float target_y_final)
{
#pragma HLS INLINE off

    static const float inv_conn_lut[33] = {
        10.0f,1.0f,0.5f,0.3333f,0.25f,0.2f,0.1666f,0.1428f,
        0.125f,0.1111f,0.1f,0.0909f,0.0833f,0.0769f,0.0714f,
        0.0666f,0.0625f,0.0588f,0.0555f,0.0526f,0.05f,
        0.0476f,0.0454f,0.0434f,0.0416f,0.04f,0.0384f,
        0.0370f,0.0357f,0.0344f,0.0333f,0.0322f,0.03125f
    };

    // ------------------------------------------------------------
    // Partial accumulators to break loop-carried dependency
    // ------------------------------------------------------------
    float dist_acc[4]   = {0.0f, 0.0f, 0.0f, 0.0f};
    float smooth_acc[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    float conn_acc[4]   = {0.0f, 0.0f, 0.0f, 0.0f};
#pragma HLS ARRAY_PARTITION variable=dist_acc complete dim=1
#pragma HLS ARRAY_PARTITION variable=smooth_acc complete dim=1
#pragma HLS ARRAY_PARTITION variable=conn_acc complete dim=1

    // ------------------------------------------------------------
    // Sliding window registers
    // ------------------------------------------------------------
    coord16_t x_prev = 0, y_prev = 0;
    coord16_t x_curr = 0, y_curr = 0;
    coord16_t x_next = 0, y_next = 0;

    bool has_prev = false;
    bool has_curr = false;

    // Save first and last waypoint for boundary terms
    coord16_t x_first = 0, y_first = 0;
    coord16_t x_last  = 0, y_last  = 0;
    bool has_first = false;

    // ------------------------------------------------------------
    // Guard
    // ------------------------------------------------------------
    if (num_dimensions == 0) {
        float dx = target_x_final - start_x_final;
        float dy = target_y_final - start_y_final;
        return EUCLIDEAN_DISTANCE_WEIGHT * (dx * dx + dy * dy);
    }

    // ------------------------------------------------------------
    // Main fused loop
    // ------------------------------------------------------------
MAIN_LOOP:
    for (int k = 0; k < MAX_DIMENSIONS; k++) {
#pragma HLS PIPELINE II=1

        if (k >= (int)num_dimensions)
            break;

        int lane = k & 3;

        DimensionId d = (DimensionId)k;
        LocalId loc = indPathLocId[k];

        ap_uint<8> dim_count = dimensions[d].count;
        if (dim_count == 0)
            continue;

        if (loc >= dim_count)
            loc = loc % dim_count;

        // Shared waypoint read
        WaypointCoords wp = wp_coords[d][loc];
        x_next = wp.range(15, 0);
        y_next = wp.range(31, 16);

        // Save first waypoint once
        if (!has_first) {
            x_first = x_next;
            y_first = y_next;
            has_first = true;
        }

        // Connectivity objective
        ConnCount c = forward_conn_count[d][loc];
        conn_acc[lane] += inv_conn_lut[c];

        // Distance objective: internal segments
        if (has_curr) {
            delta17_t dx = (delta17_t)x_next - (delta17_t)x_curr;
            delta17_t dy = (delta17_t)y_next - (delta17_t)y_curr;

            float fx = (float)dx * 0.0625f;
            float fy = (float)dy * 0.0625f;

            dist_acc[lane] += fx * fx + fy * fy;
        }

        // Smoothness objective: internal turns
        if (has_prev && has_curr) {
            delta17_t dx1 = (delta17_t)x_curr - (delta17_t)x_prev;
            delta17_t dy1 = (delta17_t)y_curr - (delta17_t)y_prev;

            delta17_t dx2 = (delta17_t)x_next - (delta17_t)x_curr;
            delta17_t dy2 = (delta17_t)y_next - (delta17_t)y_curr;

            int dot = dx1 * dx2 + dy1 * dy2;

            if (dot < 0)
                smooth_acc[lane] += (float)(-dot);
        }

        // Slide window
        x_prev = x_curr;
        y_prev = y_curr;

        x_curr = x_next;
        y_curr = y_next;

        x_last = x_next;
        y_last = y_next;

        has_prev = has_curr;
        has_curr = true;
    }

    // ------------------------------------------------------------
    // Reduce partial accumulators
    // ------------------------------------------------------------
    float cost_distance = dist_acc[0] + dist_acc[1] + dist_acc[2] + dist_acc[3];
    float cost_smooth   = smooth_acc[0] + smooth_acc[1] + smooth_acc[2] + smooth_acc[3];
    float cost_conn     = conn_acc[0] + conn_acc[1] + conn_acc[2] + conn_acc[3];

    // ------------------------------------------------------------
    // Boundary distance: START -> FIRST
    // ------------------------------------------------------------
    {
        float x0 = (float)x_first * 0.0625f;
        float y0 = (float)y_first * 0.0625f;

        float dx = x0 - start_x_final;
        float dy = y0 - start_y_final;

        cost_distance += dx * dx + dy * dy;
    }

    // ------------------------------------------------------------
    // Boundary distance: LAST -> TARGET
    // ------------------------------------------------------------
    {
        float xl = (float)x_last * 0.0625f;
        float yl = (float)y_last * 0.0625f;

        float dx = target_x_final - xl;
        float dy = target_y_final - yl;

        cost_distance += dx * dx + dy * dy;
    }

    // ------------------------------------------------------------
    // Boundary smoothness: START -> first -> second
    // ------------------------------------------------------------
    if (num_dimensions >= 2) {
        LocalId loc0 = indPathLocId[0];
        LocalId loc1 = indPathLocId[1];

        ap_uint<8> count0 = dimensions[0].count;
        ap_uint<8> count1 = dimensions[1].count;

        if (count0 != 0 && count1 != 0) {
            if (loc0 >= count0) loc0 = loc0 % count0;
            if (loc1 >= count1) loc1 = loc1 % count1;

            WaypointCoords wp0 = wp_coords[0][loc0];
            WaypointCoords wp1 = wp_coords[1][loc1];

            float x0 = (float)wp0.range(15,0) * 0.0625f;
            float y0 = (float)wp0.range(31,16) * 0.0625f;
            float x1 = (float)wp1.range(15,0) * 0.0625f;
            float y1 = (float)wp1.range(31,16) * 0.0625f;

            float dx1 = x0 - start_x_final;
            float dy1 = y0 - start_y_final;
            float dx2 = x1 - x0;
            float dy2 = y1 - y0;

            float dot = dx1 * dx2 + dy1 * dy2;
            if (dot < 0)
                cost_smooth += -dot;
        }
    }

    // ------------------------------------------------------------
    // Boundary smoothness: penultimate -> last -> TARGET
    // ------------------------------------------------------------
    if (num_dimensions >= 2) {
        DimensionId d_prev = (DimensionId)(num_dimensions - 2);
        DimensionId d_last = (DimensionId)(num_dimensions - 1);

        LocalId loc_prev = indPathLocId[num_dimensions - 2];
        LocalId loc_last = indPathLocId[num_dimensions - 1];

        ap_uint<8> count_prev = dimensions[d_prev].count;
        ap_uint<8> count_last = dimensions[d_last].count;

        if (count_prev != 0 && count_last != 0) {
            if (loc_prev >= count_prev) loc_prev = loc_prev % count_prev;
            if (loc_last >= count_last) loc_last = loc_last % count_last;

            WaypointCoords wp_prev = wp_coords[d_prev][loc_prev];
            WaypointCoords wp_last = wp_coords[d_last][loc_last];

            float xp = (float)wp_prev.range(15,0) * 0.0625f;
            float yp = (float)wp_prev.range(31,16) * 0.0625f;
            float xl = (float)wp_last.range(15,0) * 0.0625f;
            float yl = (float)wp_last.range(31,16) * 0.0625f;

            float dx1 = xl - xp;
            float dy1 = yl - yp;
            float dx2 = target_x_final - xl;
            float dy2 = target_y_final - yl;

            float dot = dx1 * dx2 + dy1 * dy2;
            if (dot < 0)
                cost_smooth += -dot;
        }
    }

    // ------------------------------------------------------------
    // Final weighted sum
    // ------------------------------------------------------------
    float fitness =
          EUCLIDEAN_DISTANCE_WEIGHT * cost_distance
        + SMOOTHNESS_WEIGHT         * cost_smooth
        + CONNECTIVITY_WEIGHT       * cost_conn;

    return fitness;
}

//#include "CalculateMultiObjectiveFitness.h"
//
//float CalculateMultiObjectiveFitness_HLS(
//    IndividualPath &indPathLocId,
//    unsigned int num_dimensions,
//    float start_x_final,
//    float start_y_final,
//    float target_x_final,
//    float target_y_final)
//{
//#pragma HLS INLINE off
//
//    float cost_distance = 0.0f;
//    float cost_smooth   = 0.0f;
//    float cost_conn     = 0.0f;
//
//    static const float inv_conn_lut[33] = {
//        10.0f,1.0f,0.5f,0.3333f,0.25f,0.2f,0.1666f,0.1428f,
//        0.125f,0.1111f,0.1f,0.0909f,0.0833f,0.0769f,0.0714f,
//        0.0666f,0.0625f,0.0588f,0.0555f,0.0526f,0.05f,
//        0.0476f,0.0454f,0.0434f,0.0416f,0.04f,0.0384f,
//        0.0370f,0.0357f,0.0344f,0.0333f,0.0322f,0.03125f
//    };
//
//    // ------------------------------------------------------------
//    // Sliding window registers (CRITICAL for II=1)
//    // ------------------------------------------------------------
//    coord16_t x_prev = 0, y_prev = 0;
//    coord16_t x_curr = 0, y_curr = 0;
//    coord16_t x_next = 0, y_next = 0;
//
//    bool has_prev = false;
//    bool has_curr = false;
//
//    // ------------------------------------------------------------
//    // MAIN LOOP
//    // ------------------------------------------------------------
//MAIN_LOOP:
//    for (int k = 0; k < MAX_DIMENSIONS; k++) {
//#pragma HLS PIPELINE II=1
//
//        if (k >= (int)num_dimensions)
//            break;
//
//        DimensionId d = (DimensionId)k;
//        LocalId loc = indPathLocId[k];
//
//        // -------------------------------
//        // LOAD ONCE (shared for all objectives)
//        // -------------------------------
//        ap_uint<8> dim_count = dimensions[d].count;
//
//        if (dim_count == 0)
//            continue;
//
//        if (loc >= dim_count)
//            loc = loc % dim_count;
//
//        WaypointCoords wp = wp_coords[d][loc];
//
//        x_next = wp.range(15,0);
//        y_next = wp.range(31,16);
//
//        // -------------------------------
//        // OBJECTIVE 3: CONNECTIVITY
//        // -------------------------------
//        ConnCount c = forward_conn_count[d][loc];
//        cost_conn += inv_conn_lut[c];
//
//        // -------------------------------
//        // OBJECTIVE 1: DISTANCE
//        // -------------------------------
//        if (has_curr) {
//            delta17_t dx = (delta17_t)x_next - (delta17_t)x_curr;
//            delta17_t dy = (delta17_t)y_next - (delta17_t)y_curr;
//
//            float fx = (float)dx * 0.0625f;
//            float fy = (float)dy * 0.0625f;
//
//            cost_distance += fx * fx + fy * fy;
//        }
//
//        // -------------------------------
//        // OBJECTIVE 2: SMOOTHNESS
//        // -------------------------------
//        if (has_prev && has_curr) {
//            delta17_t dx1 = (delta17_t)x_curr - (delta17_t)x_prev;
//            delta17_t dy1 = (delta17_t)y_curr - (delta17_t)y_prev;
//
//            delta17_t dx2 = (delta17_t)x_next - (delta17_t)x_curr;
//            delta17_t dy2 = (delta17_t)y_next - (delta17_t)y_curr;
//
//            int dot = dx1 * dx2 + dy1 * dy2;
//
//            if (dot < 0)
//                cost_smooth += (float)(-dot);
//        }
//
//        // -------------------------------
//        // SLIDE WINDOW
//        // -------------------------------
//        x_prev = x_curr;
//        y_prev = y_curr;
//
//        x_curr = x_next;
//        y_curr = y_next;
//
//        has_prev = has_curr;
//        has_curr = true;
//    }
//
//    // ------------------------------------------------------------
//    // START → FIRST
//    // ------------------------------------------------------------
//    if (num_dimensions > 0) {
//        float x0 = (float)x_curr * 0.0625f;
//        float y0 = (float)y_curr * 0.0625f;
//
//        float dx = x0 - start_x_final;
//        float dy = y0 - start_y_final;
//
//        cost_distance += dx * dx + dy * dy;
//    }
//
//    // ------------------------------------------------------------
//    // LAST → TARGET
//    // ------------------------------------------------------------
//    if (num_dimensions > 0) {
//        float x_last = (float)x_curr * 0.0625f;
//        float y_last = (float)y_curr * 0.0625f;
//
//        float dx = target_x_final - x_last;
//        float dy = target_y_final - y_last;
//
//        cost_distance += dx * dx + dy * dy;
//    }
//
//    // ------------------------------------------------------------
//    // FINAL WEIGHTED FITNESS
//    // ------------------------------------------------------------
//    float fitness =
//          EUCLIDEAN_DISTANCE_WEIGHT * cost_distance
//        + SMOOTHNESS_WEIGHT         * cost_smooth
//        + CONNECTIVITY_WEIGHT       * cost_conn;
//
//    return fitness;
//}
