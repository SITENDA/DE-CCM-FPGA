#include "CalculateSmoothness.h"

float CalculateSmoothness_HLS(
    IndividualPath &indPathLocId,
    unsigned int num_dimensions,
    float start_x_final,
    float start_y_final,
    float target_x_final,
    float target_y_final)
{
#pragma HLS INLINE off

    float smoothness = 0.0f;

    // Need at least 2 waypoints to form any turn with start/target
    if (num_dimensions < 2)
        return 0.0f;

    // ============================================================
    // 🔥 CASE 1: START → dim0 → dim1
    // ============================================================
    {
        DimensionId d0 = (DimensionId)0;
        DimensionId d1 = (DimensionId)1;

        LocalId loc0 = indPathLocId[0];
        LocalId loc1 = indPathLocId[1];

        WaypointCoords wp0 = wp_coords[d0][loc0];
        WaypointCoords wp1 = wp_coords[d1][loc1];

        coord16_t x0 = wp0.range(15,0);
        coord16_t y0 = wp0.range(31,16);
        coord16_t x1 = wp1.range(15,0);
        coord16_t y1 = wp1.range(31,16);

        // Convert start to fixed domain
        float x_start = start_x_final;
        float y_start = start_y_final;

        float x0f = (float)x0 * 0.0625f;
        float y0f = (float)y0 * 0.0625f;
        float x1f = (float)x1 * 0.0625f;
        float y1f = (float)y1 * 0.0625f;

        float dx1 = x0f - x_start;
        float dy1 = y0f - y_start;

        float dx2 = x1f - x0f;
        float dy2 = y1f - y0f;

        float dot = dx1 * dx2 + dy1 * dy2;

        if (dot < 0)
            smoothness += -dot;
    }

    // ============================================================
    // 🔥 CASE 2: INTERNAL (same as your original)
    // ============================================================
SMOOTH_LOOP:
    for (int k = 1; k < MAX_DIMENSIONS - 1; k++) {
#pragma HLS PIPELINE II=1

        if (k >= (int)(num_dimensions - 1))
            break;

        DimensionId d_prev = (DimensionId)(k - 1);
        DimensionId d_curr = (DimensionId)k;
        DimensionId d_next = (DimensionId)(k + 1);

        LocalId loc_prev = indPathLocId[k - 1];
        LocalId loc_curr = indPathLocId[k];
        LocalId loc_next = indPathLocId[k + 1];

        WaypointCoords wp_prev = wp_coords[d_prev][loc_prev];
        WaypointCoords wp_curr = wp_coords[d_curr][loc_curr];
        WaypointCoords wp_next = wp_coords[d_next][loc_next];

        coord16_t x_prev = wp_prev.range(15,0);
        coord16_t y_prev = wp_prev.range(31,16);
        coord16_t x_curr = wp_curr.range(15,0);
        coord16_t y_curr = wp_curr.range(31,16);
        coord16_t x_next = wp_next.range(15,0);
        coord16_t y_next = wp_next.range(31,16);

        delta17_t dx1 = (delta17_t)x_curr - (delta17_t)x_prev;
        delta17_t dy1 = (delta17_t)y_curr - (delta17_t)y_prev;

        delta17_t dx2 = (delta17_t)x_next - (delta17_t)x_curr;
        delta17_t dy2 = (delta17_t)y_next - (delta17_t)y_curr;

        int dot = dx1 * dx2 + dy1 * dy2;

        if (dot < 0)
            smoothness += (float)(-dot);
    }

    // ============================================================
    // 🔥 CASE 3: dim(N-2) → dim(N-1) → TARGET
    // ============================================================
    {
        DimensionId d_last = (DimensionId)(num_dimensions - 1);
        DimensionId d_prev = (DimensionId)(num_dimensions - 2);

        LocalId loc_prev = indPathLocId[num_dimensions - 2];
        LocalId loc_last = indPathLocId[num_dimensions - 1];

        WaypointCoords wp_prev = wp_coords[d_prev][loc_prev];
        WaypointCoords wp_last = wp_coords[d_last][loc_last];

        coord16_t x_prev = wp_prev.range(15,0);
        coord16_t y_prev = wp_prev.range(31,16);
        coord16_t x_last = wp_last.range(15,0);
        coord16_t y_last = wp_last.range(31,16);

        float x_prev_f = (float)x_prev * 0.0625f;
        float y_prev_f = (float)y_prev * 0.0625f;
        float x_last_f = (float)x_last * 0.0625f;
        float y_last_f = (float)y_last * 0.0625f;

        float dx1 = x_last_f - x_prev_f;
        float dy1 = y_last_f - y_prev_f;

        float dx2 = target_x_final - x_last_f;
        float dy2 = target_y_final - y_last_f;

        float dot = dx1 * dx2 + dy1 * dy2;

        if (dot < 0)
            smoothness += -dot;
    }

    return smoothness;
}
