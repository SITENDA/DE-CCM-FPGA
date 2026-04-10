//  slices.c

#include "slices.h"

int PartitionIntervalEvenly(
    double interval_min,
    double interval_max,
    uint32_t slice_count,
    AxisSlice *slices_out
)
{
    if (slice_count == 0 || slices_out == NULL) {
        return -1;
    }

    double total_width = interval_max - interval_min;
    double slice_width = total_width / (double)slice_count;

    for (uint32_t i = 0; i < slice_count; i++) {

        double min_val = interval_min + ((double)i * slice_width);
        double max_val = min_val + slice_width;

        slices_out[i].min   = min_val;
        slices_out[i].max   = max_val;
        slices_out[i].index = i;
    }

    return slice_count;
}

int FindRotatedRectangularBoundaryFromDDR(
    FATFS *fatfs,
    PolygonVertex *vertices,
    uint32_t total_vertices,
    const char *output_csv,
    const char *output_bin,
    double padding,
    double *out_min_x,
    double *out_min_y,
    double *out_max_x,
    double *out_max_y
)
{
    FIL out_csv_file, out_bin_file;
    FRESULT res;
    UINT bw;

    xil_printf("\r\n=====================================\r\n");
    xil_printf(" 🔹 Computing Rectangular Boundary (DDR)\r\n");
    xil_printf("=====================================\r\n");

    if (total_vertices == 0) {
        xil_printf("❌ No vertices in DDR\r\n");
        return -1;
    }

    // --------------------------------------------
    // Compute Bounds from DDR
    // --------------------------------------------
    double min_x = 1e30;
    double min_y = 1e30;
    double max_x = -1e30;
    double max_y = -1e30;

    for (uint32_t i = 0; i < total_vertices; i++) {

        double x = vertices[i].x;
        double y = vertices[i].y;

        if (x < min_x) min_x = x;
        if (y < min_y) min_y = y;
        if (x > max_x) max_x = x;
        if (y > max_y) max_y = y;
    }

    // --------------------------------------------
    // Apply Padding
    // --------------------------------------------
    min_x -= padding;
    min_y -= padding;
    max_x += padding;
    max_y += padding;

    if (out_min_x) *out_min_x = min_x;
    if (out_min_y) *out_min_y = min_y;
    if (out_max_x) *out_max_x = max_x;
    if (out_max_y) *out_max_y = max_y;

    xil_printf("Boundary:\r\n");
    xil_printf("MinX: "); print_double("", min_x); xil_printf("\r\n");
    xil_printf("MinY: "); print_double("", min_y); xil_printf("\r\n");
    xil_printf("MaxX: "); print_double("", max_x); xil_printf("\r\n");
    xil_printf("MaxY: "); print_double("", max_y); xil_printf("\r\n");

    // --------------------------------------------
    // Optional: Write Boundary CSV
    // --------------------------------------------
    res = f_open(&out_csv_file, output_csv,
                 FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK)
        return -1;

    f_printf(&out_csv_file,
             "geom_id,geom_type,vertex_id,x,y\r\n");

    uint32_t geom_id = 9999;
    uint8_t geom_type = 0;

    double bx[5] = { min_x, max_x, max_x, min_x, min_x };
    double by[5] = { min_y, min_y, max_y, max_y, min_y };

    for (int i = 0; i < 5; i++) {
        f_printf(&out_csv_file,
                 "%u,%u,%u,%.12lf,%.12lf\r\n",
                 geom_id, geom_type, i,
                 bx[i], by[i]);
    }

    f_close(&out_csv_file);

    // --------------------------------------------
    // Optional: Write Boundary BIN
    // --------------------------------------------
    res = f_open(&out_bin_file, output_bin,
                 FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK)
        return -1;

    f_write(&out_bin_file, &geom_type, 1, &bw);

    uint16_t vertex_count = 5;
    f_write(&out_bin_file, &vertex_count,
            sizeof(uint16_t), &bw);

    for (int i = 0; i < 5; i++) {
        f_write(&out_bin_file, &bx[i], sizeof(double), &bw);
        f_write(&out_bin_file, &by[i], sizeof(double), &bw);
    }

    f_close(&out_bin_file);

    xil_printf("✔ Rectangular Boundary Created (DDR-based)\r\n");

    return 1;
}

int GenerateHorizontalSlicesFromBoundary(
    double min_y,
    double max_y,
    uint32_t slice_count,
    AxisSlice *rows_out
)
{
    if (slice_count == 0 || rows_out == NULL)
        return -1;

    double total_height = max_y - min_y;

    if (total_height <= 0.0)
        return -1;

    double band_height = total_height / (double)slice_count;

    // --------------------------------------------
    // Create TOP → BOTTOM bands
    // --------------------------------------------
    for (uint32_t r = 0; r < slice_count; r++) {

        double y_top    = max_y - ((double)r * band_height);
        double y_bottom = y_top - band_height;

        rows_out[r].min   = y_bottom;
        rows_out[r].max   = y_top;
        rows_out[r].index = r;
    }

    xil_printf("✔ Horizontal slices generated: %u\r\n", slice_count);

    return slice_count;
}


uint16_t CalculateDimensionFreeRatio(
    double slice_x_min,
    double slice_x_max,
    double boundary_y_min,
    double boundary_y_max,
    PolygonVertex *vertices,
    uint32_t total_vertices
) {
    double total_height = boundary_y_max - boundary_y_min;
    if (total_height <= 0) return 256; // 100% in Q8.8

    double slice_center_x = (slice_x_min + slice_x_max) / 2.0;
    double blocked_height = 0;

    // We use a simplified vertical-scanline approach: 
    // Check which polygons intersect the center-line of this dimension slice.
    uint32_t current_start = 0;
    while (current_start < total_vertices) {
        uint32_t geom_id = vertices[current_start].geom_id;
        uint32_t next_start = current_start;
        
        double poly_min_y = 1e30, poly_max_y = -1e30;
        bool intersects_x = false;

        // Find the range of this specific polygon
        while (next_start < total_vertices && vertices[next_start].geom_id == geom_id) {
            uint32_t v1 = next_start;
            uint32_t v2 = (next_start + 1 < total_vertices && vertices[next_start + 1].geom_id == geom_id) 
                          ? next_start + 1 : current_start;

            double x1 = vertices[v1].x;
            double x2 = vertices[v2].x;
            
            // Check if this slice_x is between the edge's x-coordinates
            if ((x1 <= slice_center_x && x2 >= slice_center_x) || 
                (x2 <= slice_center_x && x1 >= slice_center_x)) {
                intersects_x = true;
            }

            if (vertices[v1].y < poly_min_y) poly_min_y = vertices[v1].y;
            if (vertices[v1].y > poly_max_y) poly_max_y = vertices[v1].y;

            next_start++;
        }

        if (intersects_x) {
            // Clamp to boundary
            double y_top = (poly_max_y > boundary_y_max) ? boundary_y_max : poly_max_y;
            double y_bot = (poly_min_y < boundary_y_min) ? boundary_y_min : poly_min_y;
            if (y_top > y_bot) {
                blocked_height += (y_top - y_bot);
            }
        }
        current_start = next_start;
    }

    double free_height = total_height - blocked_height;
    if (free_height < 0) free_height = 0;

    double ratio = free_height / total_height;
    // Convert to Q8.8 (0.0 -> 0, 1.0 -> 256)
    return (uint16_t)(ratio * 256.0);
}

// Helper for qsort to sort waypoints by X coordinate
int compareWaypointsX(const void *a, const void *b) {
    CornerWaypoint *wa = (CornerWaypoint *)a;
    CornerWaypoint *wb = (CornerWaypoint *)b;
    if (wa->x < wb->x) return -1;
    if (wa->x > wb->x) return 1;
    return 0;
}

/**
 * Generates vertical slices (dimensions) based on corner waypoint distribution.
 * * Rules:
 * 1. Max 128 dimensions.
 * 2. Minimum dimension width is 15m.
 * 3. Each dimension MUST contain at least 4 corner waypoints.
 * 4. Bounding lines are placed at the midpoint between clusters.
 */
int PartitionDimensionsByWaypoints(
    double boundary_min_x,
    double boundary_max_x,
    CornerWaypoint *corners,
    uint32_t corner_count,
    AxisSlice *slices_out,
    uint32_t max_slices
) {
    if (corner_count == 0 || slices_out == NULL || max_slices == 0) {
        return -1;
    }

    // 1. Ensure corners are sorted by X-coordinate
    qsort(corners, corner_count, sizeof(CornerWaypoint), compareWaypointsX);

    uint32_t slice_idx = 0;
    double current_slice_start = boundary_min_x;
    uint32_t i = 0;

    while (i < corner_count && slice_idx < max_slices) {
        uint32_t points_in_current_slice = 1;
        uint32_t cluster_start_idx = i;

        // 2. Consume points until we meet both the 15m width AND the 4-point count
        while (i < corner_count - 1) {
            double next_pt_x = corners[i+1].x;
            double current_width = next_pt_x - current_slice_start;

            // Condition: Keep adding points if we have fewer than 8 points 
            // OR if the width is still less than 15.0 meters.
            if (points_in_current_slice < 8 || current_width < 15.0) {
                i++;
                points_in_current_slice++;
            } else {
                // Both conditions met: we have >= 8 points and >= 15m width.
                break;
            }
        }

        // 'i' is now the index of the last waypoint allowed in this dimension
        double last_pt_x = corners[i].x;
        double next_boundary;

        // 3. Determine the boundary for the next slice
        if (i < corner_count - 1 && slice_idx < (max_slices - 1)) {
            // Midpoint split logic to center waypoints within the slice
            double next_pt_x = corners[i+1].x;
            next_boundary = last_pt_x + (next_pt_x - last_pt_x) / 2.0;
        } else {
            // Extend the last slice to the boundary limit
            next_boundary = boundary_max_x;
            // Ensure we consume all remaining points into the last slice
            i = corner_count - 1; 
        }

        // 4. Fill Slice data
        slices_out[slice_idx].min = current_slice_start;
        slices_out[slice_idx].max = next_boundary;
        slices_out[slice_idx].index = slice_idx;

        // Prepare for next iteration
        current_slice_start = next_boundary;
        slice_idx++;
        i++; 
    }

    // Edge case: Final safety check for the last boundary
    if (slice_idx > 0) {
        slices_out[slice_idx - 1].max = boundary_max_x;
    }

    return (int)slice_idx;
}