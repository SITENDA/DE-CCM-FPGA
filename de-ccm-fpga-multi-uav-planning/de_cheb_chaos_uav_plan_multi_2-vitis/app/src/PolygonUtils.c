#include "PolygonUtils.h"
#include "SegmentIntersectionHelpers.h"

int PointInPolygon(const Polygon2D *poly, double x, double y)
{
    int inside = 0;
    uint32_t i, j;

    for (i = 0, j = poly->vertex_count - 1; i < poly->vertex_count; j = i++) {

        double xi = poly->vertices[i].x;
        double yi = poly->vertices[i].y;
        double xj = poly->vertices[j].x;
        double yj = poly->vertices[j].y;

        int intersect = ((yi > y) != (yj > y)) &&
                        (x < (xj - xi) * (y - yi) / (yj - yi + 1e-12) + xi);

        if (intersect)
            inside = !inside;
    }

    return inside;
}

int PointInPolygon_DDR(
    double px,
    double py,
    const PolygonVertex *vertices,
    uint32_t start_index,
    uint32_t end_index   // exclusive
)
{
    int inside = 0;

    for (uint32_t i = start_index, j = end_index - 1;
         i < end_index;
         j = i++)
    {
        double xi = vertices[i].x;
        double yi = vertices[i].y;
        double xj = vertices[j].x;
        double yj = vertices[j].y;

        int intersect =
            ((yi > py) != (yj > py)) &&
            (px < (xj - xi) * (py - yi) / (yj - yi + 1e-12) + xi);

        if (intersect)
            inside = !inside;
    }

    return inside;
}



int LoadPolygonsFromCSV(
    FATFS *fatfs,
    const char *csv_path,
    Polygon2D *polygons,
    uint32_t max_polygons
)
{
    FIL file;
    FRESULT res;
    char line[256];

    f_mount(fatfs, "0:/", 1);

    res = f_open(&file, csv_path, FA_READ);
    if (res != FR_OK) return -1;

    f_gets(line, sizeof(line), &file); // skip header

    uint32_t current_geom = 0xFFFFFFFF;
    uint32_t poly_index = 0;

    while (f_gets(line, sizeof(line), &file)) {

        char *token;
        uint32_t geom_id, geom_type, vertex_id;
        double x, y;

        token = strtok(line, ",");
        if (!token) continue;
        geom_id = (uint32_t)strtoul(token, NULL, 10);

        token = strtok(NULL, ",");
        if (!token) continue;
        geom_type = (uint32_t)strtoul(token, NULL, 10);

        token = strtok(NULL, ",");
        if (!token) continue;
        vertex_id = (uint32_t)strtoul(token, NULL, 10);

        token = strtok(NULL, ",");
        if (!token) continue;
        x = strtod(token, NULL);

        token = strtok(NULL, ",");
        if (!token) continue;
        y = strtod(token, NULL);

        if (geom_type != 0)
            continue;

        if (geom_id != current_geom) {

            if (poly_index >= max_polygons)
                break;

            current_geom = geom_id;
            polygons[poly_index].vertex_count = 0;
            poly_index++;
        }

        Polygon2D *poly = &polygons[poly_index - 1];

        if (poly->vertex_count < MAX_VERTICES) {
            poly->vertices[poly->vertex_count].x = x;
            poly->vertices[poly->vertex_count].y = y;
            poly->vertex_count++;
        }
    }

    f_close(&file);
    return poly_index;
}


int PoissonDiskSamplePolygons(
    Polygon2D *polygons,
    uint32_t num_polygons,
    double min_dist,
    uint32_t max_points,
    Point2D *out_samples
)
{
    uint32_t sample_count = 0;
    uint32_t attempts = 0;
    uint32_t max_attempts = max_points * 50;

    // Compute global bounding box
    double min_x = 1e30, min_y = 1e30;
    double max_x = -1e30, max_y = -1e30;

    for (uint32_t p = 0; p < num_polygons; p++) {
        for (uint32_t v = 0; v < polygons[p].vertex_count; v++) {

            double x = polygons[p].vertices[v].x;
            double y = polygons[p].vertices[v].y;

            if (x < min_x) min_x = x;
            if (y < min_y) min_y = y;
            if (x > max_x) max_x = x;
            if (y > max_y) max_y = y;
        }
    }

    while (sample_count < max_points && attempts < max_attempts) {

        attempts++;

        double rx = min_x + ((double)rand() / RAND_MAX) * (max_x - min_x);
        double ry = min_y + ((double)rand() / RAND_MAX) * (max_y - min_y);

        // Check inside ANY polygon
        int inside = 0;
        for (uint32_t p = 0; p < num_polygons; p++) {
            if (PointInPolygon(&polygons[p], rx, ry)) {
                inside = 1;
                break;
            }
        }

        if (!inside)
            continue;

        // Check minimum distance
        int too_close = 0;
        for (uint32_t i = 0; i < sample_count; i++) {

            double dx = rx - out_samples[i].x;
            double dy = ry - out_samples[i].y;

            if ((dx * dx + dy * dy) < (min_dist * min_dist)) {
                too_close = 1;
                break;
            }
        }

        if (!too_close) {
            out_samples[sample_count].x = rx;
            out_samples[sample_count].y = ry;
            sample_count++;
        }
    }

    xil_printf("✔ Poisson Samples Generated: %d\r\n", sample_count);

    return sample_count;
}

int PoissonDiskSampleFromDDR(
    PolygonVertex *vertices,
    uint32_t total_vertices,
    uint32_t total_geometries,
    double min_dist,
    uint32_t max_points,
    Point2D *out_samples
)
{
    uint32_t sample_count = 0;
    uint32_t attempts = 0;
    uint32_t max_attempts = max_points * 50;

    if (total_vertices == 0 || total_geometries == 0)
        return 0;

    // ============================================================
    // 1️⃣ Compute global bounding box from flat vertices
    // ============================================================

    double min_x = 1e30, min_y = 1e30;
    double max_x = -1e30, max_y = -1e30;

    for (uint32_t i = 0; i < total_vertices; i++) {

        double x = vertices[i].x;
        double y = vertices[i].y;

        if (x < min_x) min_x = x;
        if (y < min_y) min_y = y;
        if (x > max_x) max_x = x;
        if (y > max_y) max_y = y;
    }

    // ============================================================
    // 2️⃣ Sampling Loop
    // ============================================================

    while (sample_count < max_points && attempts < max_attempts) {

        attempts++;

        double rx = min_x + ((double)rand() / RAND_MAX) * (max_x - min_x);
        double ry = min_y + ((double)rand() / RAND_MAX) * (max_y - min_y);

        // --------------------------------------------------------
        // Check inside ANY polygon (flat version)
        // --------------------------------------------------------

        int inside = 0;

        uint32_t index = 0;

        for (uint32_t g = 0; g < total_geometries; g++) {

            uint32_t start = index;

            // Find range of this geometry
            uint32_t geom_id = vertices[index].geom_id;

            while (index < total_vertices &&
                   vertices[index].geom_id == geom_id)
            {
                index++;
            }

            uint32_t end = index; // one past last

            // Ray casting algorithm
            int c = 0;

            for (uint32_t i = start, j = end - 1;
                 i < end;
                 j = i++)
            {
                double xi = vertices[i].x;
                double yi = vertices[i].y;
                double xj = vertices[j].x;
                double yj = vertices[j].y;

                int intersect =
                    ((yi > ry) != (yj > ry)) &&
                    (rx < (xj - xi) * (ry - yi) / (yj - yi + 1e-12) + xi);

                if (intersect)
                    c = !c;
            }

            if (c) {
                inside = 1;
                break;
            }
        }

        if (!inside)
            continue;

        // --------------------------------------------------------
        // Minimum distance check
        // --------------------------------------------------------

        int too_close = 0;

        for (uint32_t i = 0; i < sample_count; i++) {

            double dx = rx - out_samples[i].x;
            double dy = ry - out_samples[i].y;

            if ((dx * dx + dy * dy) < (min_dist * min_dist)) {
                too_close = 1;
                break;
            }
        }

        if (!too_close) {
            out_samples[sample_count].x = rx;
            out_samples[sample_count].y = ry;
            sample_count++;
        }
    }

    xil_printf("✔ Poisson Samples Generated (DDR): %d\r\n", sample_count);

    return sample_count;
}


void MapWaypointsToPlFormat(
    AxisSlice *src_slices,      // Input AxisSlices
    uint32_t num_slices,        // Total dimensions generated
    CornerWaypoint *src_corners,// Input corner waypoints
    uint32_t total_corners,     // Total corners generated
    PS_Dimension *dims_out,     // PL Format Output
    PS_Waypoint *wpts_out,       // PL Format Output
    uint32_t max_points_per_dim
) {
    uint32_t global_wpt_count = 0;

    for (uint32_t d = 0; d < num_slices; d++) {
        // Initialize PL Dimension structure
        dims_out[d].dimension_id  = (uint8_t)d;
        dims_out[d].min_val       = (float)src_slices[d].min;
        dims_out[d].max_val       = (float)src_slices[d].max;
        dims_out[d].num_waypoints = 0; // Will increment as we find points
        dims_out[d].free_ratio    = 0; // Default
        dims_out[d].reserved      = 0;

        uint8_t local_id_counter = 0;

        // Find waypoints belonging to this dimension
        for (uint32_t c = 0; c < total_corners; c++) {
            // Check if waypoint X falls within this dimension's vertical slice
            // Note: Since PartitionDimensionsByWaypoints sorts waypoints, 
            // this could be optimized, but linear scan is safe.
            // if (src_corners[c].x >= src_slices[d].min && src_corners[c].x < src_slices[d].max) {
                
            //     if (local_id_counter < max_points_per_dim) {
            //         uint32_t idx = global_wpt_count;

            //         // Fill Waypoint in PL format
            //         wpts_out[idx].x_q12_4       = float_to_q12_4_ps(src_corners[c].x);
            //         wpts_out[idx].y_q12_4       = float_to_q12_4_ps(src_corners[c].y);
            //         wpts_out[idx].dimension_id  = (uint8_t)d;
            //         wpts_out[idx].local_id      = local_id_counter;
            //         wpts_out[idx].connectivity  = 0; // Calculated in later connectivity stage
                    
            //         local_id_counter++;
            //         global_wpt_count++;
            //     }
            // }

            // Inside MapWaypointsToPlFormat...
            if (src_corners[c].x >= src_slices[d].min && src_corners[c].x < src_slices[d].max) {
                if (local_id_counter < MAX_POINTS_PER_DIM) {
                    // FIXED INDEXING: Use the dimension block start
                    uint32_t idx = (d * MAX_POINTS_PER_DIM) + local_id_counter;

                    wpts_out[idx].x_q12_4       = float_to_q12_4_ps(src_corners[c].x);
                    wpts_out[idx].y_q12_4       = float_to_q12_4_ps(src_corners[c].y);
                    wpts_out[idx].dimension_id  = (uint8_t)d;
                    wpts_out[idx].local_id      = local_id_counter;
                    wpts_out[idx].forward_connectivity  = 0; 
                    wpts_out[idx].x_double = src_corners[c].x;
                    wpts_out[idx].y_double = src_corners[c].y;
                    
                    local_id_counter++;
                }
            }
        }
        
        // Record how many points we actually found for this dimension
        dims_out[d].num_waypoints = local_id_counter;
        
        // xil_printf("Dim[%d]: %.2f to %.2f, Waypoints: %d\r\n", 
        //            d, dims_out[d].min_val, dims_out[d].max_val, dims_out[d].num_waypoints);
    }
}

/**
 * Calculates Euclidean distance between two points.
 */
float get_dist(float x1, float y1, float x2, float y2) {
    float dx = x1 - x2;
    float dy = y1 - y2;
    return sqrtf(dx*dx + dy*dy);
}

/**
 * Checks if a point (x, y) is inside any of the defined polygons.
 * Returns true if inside an obstacle, false if in free space.
 */
bool IsPointInObstacle(
    float x, float y,
    PolygonVertex *vertices,
    PolygonRange *ranges,
    uint32_t num_polygons
) {
    for (uint32_t i = 0; i < num_polygons; i++) {
        // Optimization: Quick bounding box check first
        if (x < ranges[i].min_x || x > ranges[i].max_x ||
            y < ranges[i].min_y || y > ranges[i].max_y) {
            continue;
        }

        // Ray-casting algorithm to check if point is inside polygon
        bool inside = false;
        uint32_t start = ranges[i].start_vertex_index;
        uint32_t end = start + ranges[i].vertex_count;

        for (uint32_t j = start, k = end - 1; j < end; k = j++) {
            if (((vertices[j].y > y) != (vertices[k].y > y)) &&
                (x < (vertices[k].x - vertices[j].x) * (y - vertices[j].y) / 
                (vertices[k].y - vertices[j].y) + vertices[j].x)) {
                inside = !inside;
            }
        }
        if (inside) return true; // Found point inside an obstacle
    }
    return false; // Point is in free space
}

/**
 * Tops up each dimension to MAX_POINTS_PER_DIM using Poisson-style sampling.
 * Boundary: dims[d].min/max for X, boundary_min_y/max_y for Y.
 * Ensures existing points are preserved and new points are added at the
 * correct array indices.
 */
/**
 * Tops up each dimension to MAX_POINTS_PER_DIM using Poisson-style sampling.
 * Now includes IsPointInObstacle check to ensure points are only generated in free space.
 */
void TopUpDimensionsWithPoisson(
    PS_Dimension *dims_out, 
    PS_Waypoint *wpts_out,
    double boundary_min_y,
    double boundary_max_y,
    PolygonVertex *obs_vertices,  // Added: Obstacle data
    PolygonRange *obs_ranges,    // Added: Range data
    uint32_t num_polygons        // Added: Total polygon count
) {
    xil_printf("\r\n--- Starting Poisson Disk Top-up (Free Space Only) ---\r\n");

    for (int d = 0; d < MAX_DIMENSIONS; d++) {
        if (d > 0 && dims_out[d].min_val == 0.0f && dims_out[d].max_val == 0.0f) break;

        int current_count = dims_out[d].num_waypoints;
        int target_count = MAX_POINTS_PER_DIM;
        
        if (current_count >= target_count) continue;

        double x_min = dims_out[d].min_val;
        double x_max = dims_out[d].max_val;
        double y_min = boundary_min_y;
        double y_max = boundary_max_y;

        double radius = 10.0f; 
        int attempts_before_radius_drop = 100; // Increased attempts for tight free spaces

        while (current_count < target_count) {
            int found_this_iter = 0;
            
            for (int attempt = 0; attempt < attempts_before_radius_drop; attempt++) {
                double candidate_x = x_min + ((float)rand() / RAND_MAX) * (x_max - x_min);
                double candidate_y = y_min + ((float)rand() / RAND_MAX) * (y_max - y_min);

                // --- 1. FREE SPACE CHECK ---
                // If candidate is inside an obstacle, skip it immediately
                if (IsPointInObstacle(candidate_x, candidate_y, obs_vertices, obs_ranges, num_polygons)) {
                    continue;
                }

                // --- 2. DISTANCE (POISSON) CHECK ---
                int too_close = 0;
                for (int p = 0; p < current_count; p++) {
                    int wp_idx = (d * MAX_POINTS_PER_DIM) + p;
                    float ex_x = (float)wpts_out[wp_idx].x_q12_4 / 16.0f;
                    float ex_y = (float)wpts_out[wp_idx].y_q12_4 / 16.0f;

                    if (get_dist(candidate_x, candidate_y, ex_x, ex_y) < radius) {
                        too_close = 1;
                        break;
                    }
                }

                if (!too_close) {
                    int new_wp_idx = (d * MAX_POINTS_PER_DIM) + current_count;
                    wpts_out[new_wp_idx].x_q12_4 = float_to_q12_4_ps(candidate_x);
                    wpts_out[new_wp_idx].y_q12_4 = float_to_q12_4_ps(candidate_y);
                    wpts_out[new_wp_idx].dimension_id = (uint8_t)d;
                    wpts_out[new_wp_idx].local_id = (uint8_t)current_count;
                    wpts_out[new_wp_idx].forward_connectivity = 0;
                    wpts_out[new_wp_idx].x_double = candidate_x;
                    wpts_out[new_wp_idx].y_double = candidate_y;

                    current_count++;
                    found_this_iter = 1;
                    if (current_count >= target_count) break;
                }
            }

            // Radius relaxation: helps if the free space is very narrow
            if (!found_this_iter) {
                radius *= 0.85f;
                if (radius < 1.0f) {
                    // Safety break: if we can't find space even with 1m radius, 
                    // the dimension might be completely blocked.
                    break; 
                }
            }
        }
        dims_out[d].num_waypoints = (uint8_t)current_count;
    }
    xil_printf("✅ Poisson Top-up complete.\r\n");
}

/**
 * Validates and tops up waypoints with a "Reachability Guarantee."
 * Ensures every point in Dim D can reach at least one point in Dim D+1.
 */
void ValidateAndTopUpConnectivity(
    PS_Dimension *dims_out, 
    PS_Waypoint *wpts_out,
    double boundary_min_y,
    double boundary_max_y,
    PolygonVertex *obs_vertices,
    PolygonRange *obs_ranges,
    uint32_t num_polygons,
    double target_x, double target_y,
    int num_dims
) {
    xil_printf("\r\n--- Starting Connectivity-Aware Top-up ---\r\n");

    // We work BACKWARDS from the last dimension to the first
    for (int d = num_dims - 1; d >= 0; d--) {
        int current_count = dims_out[d].num_waypoints;
        int target_count = MAX_POINTS_PER_DIM;
        
        float x_min = dims_out[d].min_val;
        float x_max = dims_out[d].max_val;
        float y_min = (float)boundary_min_y;
        float y_max = (float)boundary_max_y;

        // Process all 32 slots
        for (int p = 0; p < target_count; p++) {
            int wp_idx = (d * MAX_POINTS_PER_DIM) + p;
            bool is_valid = false;
            int attempts = 0;

            // If it's an existing corner waypoint, we still check its connectivity
            // if it fails, we treat it like a gap and re-sample it.
            while (!is_valid && attempts < 200) {
                attempts++;
                double cx, cy;

                if (p < current_count && attempts == 1) {
                    // Try the existing corner first
                    cx = (float)wpts_out[wp_idx].x_q12_4 / 16.0f;
                    cy = (float)wpts_out[wp_idx].y_q12_4 / 16.0f;
                } else {
                    // Generate new candidate
                    cx = x_min + ((float)rand() / RAND_MAX) * (x_max - x_min);
                    cy = y_min + ((float)rand() / RAND_MAX) * (y_max - y_min);
                }

                // 1. Basic Free Space Check
                if (IsPointInObstacle(cx, cy, obs_vertices, obs_ranges, num_polygons)) continue;

                // 2. Poisson Distance Check (against already accepted points in THIS dim)
                bool too_close = false;
                for (int prev_p = 0; prev_p < p; prev_p++) {
                    int other_idx = (d * MAX_POINTS_PER_DIM) + prev_p;
                    float ex_x = (float)wpts_out[other_idx].x_q12_4 / 16.0f;
                    float ex_y = (float)wpts_out[other_idx].y_q12_4 / 16.0f;
                    if (get_dist(cx, cy, ex_x, ex_y) < 5.0f) { // Adjusted radius
                        too_close = true; break;
                    }
                }
                if (too_close) continue;

                // 3. CONNECTIVITY CHECK (The Key Step)
                if (d == num_dims - 1) {
                    // Final Dimension: Must reach Target
                    if (SegmentIsValid_DDR(cx, cy, target_x, target_y, obs_vertices, obs_ranges, num_polygons)) {
                        is_valid = true;
                    }
                } else {
                    // Middle Dimension: Must reach AT LEAST ONE point in Dim d+1
                    for (int next_p = 0; next_p < MAX_POINTS_PER_DIM; next_p++) {
                        int next_idx = ((d + 1) * MAX_POINTS_PER_DIM) + next_p;
                        float nx = (float)wpts_out[next_idx].x_q12_4 / 16.0f;
                        float ny = (float)wpts_out[next_idx].y_q12_4 / 16.0f;

                        if (SegmentIsValid_DDR(cx, cy, nx, ny, obs_vertices, obs_ranges, num_polygons)) {
                            is_valid = true;
                            break; 
                        }
                    }
                }

                if (is_valid) {
                    wpts_out[wp_idx].x_q12_4 = float_to_q12_4_ps(cx);
                    wpts_out[wp_idx].y_q12_4 = float_to_q12_4_ps(cy);
                    wpts_out[wp_idx].dimension_id = (uint8_t)d;
                    wpts_out[wp_idx].local_id = (uint8_t)p;
                    wpts_out[wp_idx].x_double = cx;
                    wpts_out[wp_idx].y_double = cy;
                }
            }
        }
        dims_out[d].num_waypoints = MAX_POINTS_PER_DIM;
        // xil_printf("Dim[%d] connected and topped up.\r\n", d);
    }
}

/**
 * Builds the 32-bit connectivity bitmask for every waypoint.
 * Each bit 'j' in wpts_out[i].connectivity represents a Line-of-Sight 
 * connection to the waypoint with local_id 'j' in the next dimension.
 */
void GeneratePlConnectivityStrings(
    PS_Dimension *dims_out,
    PS_Waypoint *wpts_out,
    uint32_t num_dims,
    PolygonVertex *obs_vertices,
    PolygonRange *obs_ranges,
    uint32_t num_polygons
) {
    xil_printf("\r\n--- Generating 32-bit Connectivity Strings ---\r\n");

    // We only process up to num_dims - 1 because the last dimension 
    // has no "next" dimension to connect to.
    for (uint32_t d = 0; d < num_dims - 1; d++) {
        
        // Iterate through all 32 waypoints in the current dimension
        for (int i = 0; i < MAX_POINTS_PER_DIM; i++) {
            uint32_t current_wp_idx = (d * MAX_POINTS_PER_DIM) + i;
            uint32_t connectivity_mask = 0;

            float cur_x = (float)wpts_out[current_wp_idx].x_q12_4 / 16.0f;
            float cur_y = (float)wpts_out[current_wp_idx].y_q12_4 / 16.0f;

            // Check LOS against all 32 waypoints in dimension d + 1
            for (int j = 0; j < MAX_POINTS_PER_DIM; j++) {
                uint32_t next_wp_idx = ((d + 1) * MAX_POINTS_PER_DIM) + j;
                
                float next_x = (float)wpts_out[next_wp_idx].x_q12_4 / 16.0f;
                float next_y = (float)wpts_out[next_wp_idx].y_q12_4 / 16.0f;

                // Use the DDR-based segment validation (Line-of-Sight)
                if (SegmentIsValid_DDR(cur_x, cur_y, next_x, next_y, 
                                      obs_vertices, obs_ranges, num_polygons)) {
                    // Set the j-th bit to 1
                    connectivity_mask |= (1U << j);
                }
            }

            // Store the final bitmask in the PL-compatible structure
            wpts_out[current_wp_idx].forward_connectivity = connectivity_mask;
        }
        
        // if (d % 10 == 0) xil_printf("Connectivity calculated for Dim %d\r\n", d);
    }

    // Optional: Set connectivity for the last dimension to 0 (or target LOS if required)
    uint32_t last_dim_start = (num_dims - 1) * MAX_POINTS_PER_DIM;
    for (int i = 0; i < MAX_POINTS_PER_DIM; i++) {
        wpts_out[last_dim_start + i].forward_connectivity = 0;
    }

    xil_printf("✅ Connectivity strings generated successfully.\r\n");
}

/**
 * Generates a single path from Dim 0 to Dim N-1 using the connectivity strings.
 * Returns the number of hops actually made.
 */
int GenerateSinglePath_PS(
    PS_Waypoint *wpts_out,
    uint32_t num_dims,
    int *path_indices // Array to store global indices of the path
) {
    // 1. Pick a random starting point in Dimension 0
    int current_loc = rand() % MAX_POINTS_PER_DIM;
    int current_dim = 0;
    int hop_count = 0;

    int current_wp_idx = (current_dim * MAX_POINTS_PER_DIM) + current_loc;
    path_indices[hop_count++] = current_wp_idx;

    // 2. Iteratively hop using the connectivity mask
    while (current_dim < (int)num_dims - 1) {
        uint32_t mask = wpts_out[current_wp_idx].forward_connectivity;

        if (mask == 0) {
            // Dead end: This should not happen if ValidateAndTopUpConnectivity worked
            break; 
        }

        // Find all set bits in the mask to choose a valid next point
        int valid_next_locs[MAX_POINTS_PER_DIM];
        int valid_count = 0;
        for (int bit = 0; bit < MAX_POINTS_PER_DIM; bit++) {
            if (mask & (1U << bit)) {
                valid_next_locs[valid_count++] = bit;
            }
        }

        // Randomly select one of the valid next locations
        int next_loc = valid_next_locs[rand() % valid_count];
        
        current_dim++;
        current_loc = next_loc;
        current_wp_idx = (current_dim * MAX_POINTS_PER_DIM) + current_loc;
        path_indices[hop_count++] = current_wp_idx;
    }

    return hop_count;
}
