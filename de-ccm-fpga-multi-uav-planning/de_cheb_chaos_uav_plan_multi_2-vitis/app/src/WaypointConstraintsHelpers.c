//  WaypointConstraintsHelpers.c

#include "WaypointConstraintsHelpers.h"
#include <stdio.h>
#include <xil_printf.h>

int LoadBoundaryFromCSV(
    FATFS *fatfs,
    const char *boundary_csv_path,
    double *min_x,
    double *min_y,
    double *max_x,
    double *max_y
)
{
    FIL file;
    FRESULT res;
    char line[256];

    f_mount(fatfs, "0:/", 1);

    res = f_open(&file, boundary_csv_path, FA_READ);
    if (res != FR_OK) return -1;

    f_gets(line, sizeof(line), &file); // skip header

    double xs[5];
    double ys[5];
    int count = 0;

    while (f_gets(line, sizeof(line), &file) && count < 5) {

        char *token;

        token = strtok(line, ","); // geom_id
        if (!token) continue;

        token = strtok(NULL, ","); // geom_type
        if (!token) continue;

        token = strtok(NULL, ","); // vertex_id
        if (!token) continue;

        token = strtok(NULL, ",");
        xs[count] = strtod(token, NULL);

        token = strtok(NULL, ",");
        ys[count] = strtod(token, NULL);

        count++;
    }

    f_close(&file);

    *min_x = xs[0];
    *min_y = ys[0];
    *max_x = xs[2];
    *max_y = ys[2];

    return 0;
}



double DistancePointToSegment(
    double px, double py,
    double x1, double y1,
    double x2, double y2
)
{
    double dx = x2 - x1;
    double dy = y2 - y1;

    double t = ((px - x1)*dx + (py - y1)*dy) / (dx*dx + dy*dy + 1e-12);
    if (t < 0) t = 0;
    if (t > 1) t = 1;

    double proj_x = x1 + t * dx;
    double proj_y = y1 + t * dy;

    double dist_x = px - proj_x;
    double dist_y = py - proj_y;

    return sqrt(dist_x*dist_x + dist_y*dist_y);
}

double Distance(
    double x1, double y1,
    double x2, double y2)
{
    double dx = x1 - x2;
    double dy = y1 - y2;
    return sqrt(dx*dx + dy*dy);
}


int IsPointValid(
    double x,
    double y,
    const Polygon2D *obstacles,
    uint32_t num_obstacles,
    double buffer_dist
)
{
    for (uint32_t p = 0; p < num_obstacles; p++) {

        // Inside obstacle
        if (PointInPolygon(&obstacles[p], x, y))
            return 0;

        // Too close to obstacle edge
        for (uint32_t v = 0; v < obstacles[p].vertex_count - 1; v++) {

            Point2D a = obstacles[p].vertices[v];
            Point2D b = obstacles[p].vertices[v+1];

            if (DistancePointToSegment(x, y, a.x, a.y, b.x, b.y) < buffer_dist)
                return 0;
        }
    }

    return 1;
}

/**
 * Checks if a point (x, y) is valid (not inside an obstacle and not within buffer_dist).
 * Uses Bounding Box Fast-Rejection for performance.
 * * Returns: 1 if Valid (Free Space), 0 if Invalid (Collision/Too Close)
 */
int IsPointValid_DDR(
    double x,
    double y,
    const PolygonVertex *vertices,
    const PolygonRange *ranges,
    uint32_t num_polygons,
    double buffer_dist)
{
    for (uint32_t p = 0; p < num_polygons; p++)
    {
        // 1. Bounding Box Fast-Rejection (including buffer zone)
        // If the point is outside the obstacle's box + buffer, skip the whole thing.
        if (x < (ranges[p].min_x - buffer_dist) || x > (ranges[p].max_x + buffer_dist) ||
            y < (ranges[p].min_y - buffer_dist) || y > (ranges[p].max_y + buffer_dist))
        {
            continue;
        }

        uint32_t start_idx = ranges[p].start_vertex_index;
        uint32_t v_count   = ranges[p].vertex_count;
        uint32_t end_idx   = start_idx + v_count;

        // 2. Precise Interior Check (Point-in-Polygon)
        // Note: PointInPolygon_DDR should be updated to take (start_idx, end_idx)
        if (PointInPolygon_DDR(x, y, vertices, start_idx, end_idx))
        {
            return 0; // Point is inside the obstacle
        }

        // 3. Proximity Check (Distance to Segments)
        // Check every edge of the polygon to ensure we aren't within the safety buffer
        for (uint32_t i = start_idx; i < end_idx; i++)
        {
            // Use modulo to wrap the last vertex back to the first for closed loops
            uint32_t next_i = (i + 1 == end_idx) ? start_idx : i + 1;

            if (DistancePointToSegment(
                    x, y,
                    vertices[i].x,      vertices[i].y,
                    vertices[next_i].x, vertices[next_i].y)
                < buffer_dist)
            {
                return 0; // Point is too close to an edge
            }
        }
    }

    return 1; // Point passed all checks for all polygons
}


int Build192BitConnectivity_DDR(
    DimensionPoints *dimension_points,
    uint32_t D_max,

    const PolygonVertex *vertices,
    const PolygonRange  *ranges,
    uint32_t num_polygons
)
{
    xil_printf("Inside Build192BitConnectivity_DDR.\r\n");

    for (uint32_t d = 0; d < D_max; d++) {

        DimensionPoints *curr_dim = &dimension_points[d];

        for (uint32_t i = 0; i < curr_dim->count; i++) {

            Waypoint *p = &curr_dim->points[i];

            uint8_t slots[24];
            uint32_t slot_index = 0;

            // ---------------------------------------------------------
            // Check next 6 dimensions
            // ---------------------------------------------------------
            for (int jump = 6; jump >= 1; jump--) {

                int next_dim = d + jump;

                uint8_t selected[4];
                uint32_t selected_count = 0;

                if (next_dim < (int)D_max) {

                    DimensionPoints *next =
                        &dimension_points[next_dim];

                    // =====================================================
                    // Jump >= 2
                    // =====================================================
                    if (jump >= 2) {

                        for (uint32_t j = 0;
                             j < next->count;
                             j++)
                        {
                            Waypoint *n = &next->points[j];

                            if (SegmentIsValid_DDR(
                                    p->x, p->y,
                                    n->x, n->y,
                                    vertices,
                                    ranges,
                                    num_polygons))
                            {
                                selected[selected_count++] =
                                    n->local_id;

                                if (selected_count == 4)
                                    break;
                            }
                        }
                    }

                    // =====================================================
                    // Jump == 1 (special handling)
                    // =====================================================
                    else {

                        Waypoint *candidates[MAX_POINTS_PER_DIM];
                        uint32_t candidate_count = 0;

                        for (uint32_t j = 0;
                             j < next->count;
                             j++)
                        {
                            Waypoint *n = &next->points[j];

                            if (SegmentIsValid_DDR(
                                    p->x, p->y,
                                    n->x, n->y,
                                    vertices,
                                    ranges,
                                    num_polygons))
                            {
                                candidates[candidate_count++] = n;
                            }
                        }

                        // ----------------------------
                        // Small forward connectivity
                        // ----------------------------
                        if (p->forward_connectivity <= 4) {

                            for (uint32_t k = 0;
                                 k < candidate_count &&
                                 selected_count < 4;
                                 k++)
                            {
                                selected[selected_count++] =
                                    candidates[k]->local_id;
                            }
                        }

                        // ----------------------------
                        // Row proximity + distance sort
                        // ----------------------------
                        else {

                            for (uint32_t a = 0;
                                 a < candidate_count - 1;
                                 a++)
                            {
                                for (uint32_t b = a + 1;
                                     b < candidate_count;
                                     b++)
                                {
                                    uint32_t row_diff_a =
                                        abs((int)candidates[a]->row_id -
                                            (int)p->row_id);

                                    uint32_t row_diff_b =
                                        abs((int)candidates[b]->row_id -
                                            (int)p->row_id);

                                    if (row_diff_b < row_diff_a ||
                                        (row_diff_b == row_diff_a &&
                                         Distance(p->x, p->y,
                                                  candidates[b]->x,
                                                  candidates[b]->y) <
                                         Distance(p->x, p->y,
                                                  candidates[a]->x,
                                                  candidates[a]->y)))
                                    {
                                        Waypoint *tmp = candidates[a];
                                        candidates[a] = candidates[b];
                                        candidates[b] = tmp;
                                    }
                                }
                            }

                            for (uint32_t k = 0;
                                 k < candidate_count &&
                                 selected_count < 4;
                                 k++)
                            {
                                selected[selected_count++] =
                                    candidates[k]->local_id;
                            }
                        }
                    }
                }

                // Pad with invalid markers
                while (selected_count < 4) {
                    selected[selected_count++] = 127;
                }

                for (int k = 0; k < 4; k++)
                    slots[slot_index++] = selected[k];
            }

            // ---------------------------------------------------------
            // Store 192-bit connectivity
            // ---------------------------------------------------------
            for (int b = 0; b < 24; b++)
                p->connectivity_192bit[b] = slots[b];
        }
    }

    xil_printf("Finished Build192BitConnectivity_DDR.\r\n");

    return 0;
}


int AssignLocalIdsByForwardConnectivity_DDR(
    DimensionPoints *dimension_points,
    uint32_t D_max,

    const PolygonVertex *vertices,
    const PolygonRange *ranges,
    uint32_t num_polygons,

    double target_x,
    double target_y
)
{
    xil_printf("Inside AssignLocalIdsByForwardConnectivity_DDR.\r\n");

    for (uint32_t d = 0; d < D_max; d++) {

        DimensionPoints *curr = &dimension_points[d];

        // -------------------------------------------------
        // 1️⃣ Compute forward connectivity
        // -------------------------------------------------

        for (uint32_t i = 0; i < curr->count; i++) {

            Waypoint *p = &curr->points[i];
            p->forward_connectivity = 0;

            if (d < D_max - 1) {

                DimensionPoints *next =
                    &dimension_points[d + 1];

                for (uint32_t j = 0; j < next->count; j++) {

                    Waypoint *n = &next->points[j];

                    if (SegmentIsValid_DDR(
                            p->x, p->y,
                            n->x, n->y,
                            vertices,
                            ranges,
                            num_polygons))
                    {
                        p->forward_connectivity++;
                    }
                }

            } else {

                // Final dimension → check target connectivity

                if (SegmentIsValid_DDR(
                        p->x, p->y,
                        target_x, target_y,
                        vertices,
                        ranges,
                        num_polygons))
                {
                    p->forward_connectivity = 1;
                }
            }
        }

        // -------------------------------------------------
        // 2️⃣ Sort by forward_connectivity DESC
        // -------------------------------------------------

        for (uint32_t i = 0; i < curr->count; i++) {
            for (uint32_t j = i + 1; j < curr->count; j++) {

                if (curr->points[j].forward_connectivity >
                    curr->points[i].forward_connectivity)
                {
                    Waypoint tmp = curr->points[i];
                    curr->points[i] = curr->points[j];
                    curr->points[j] = tmp;
                }
            }
        }

        // -------------------------------------------------
        // 3️⃣ Assign local_id
        // -------------------------------------------------

        for (uint32_t i = 0; i < curr->count; i++) {
            curr->points[i].local_id = i;
        }
    }

    xil_printf("Finished AssignLocalIdsByForwardConnectivity_DDR.\r\n");

    return 0;
}


int ExportFinalWaypoints(
    const char *waypoints_path,
    uint32_t D_max,
    DimensionPoints *dimension_points
)
{
    xil_printf("Inside ExportFinalWaypoints.\r\n");

    FIL file;
    FRESULT res;

    res = f_open(&file, waypoints_path,
                 FA_CREATE_ALWAYS | FA_WRITE);

    if (res != FR_OK) {
        xil_printf("❌ Cannot create slice file (%d)\r\n", res);
        return -1;
    }

    // Extended CSV header
    // f_printf(&file, "x_0,y_0,dimension_id,row_id,local_id,forward_connectivity,connectivity_192bit\r\n");
    f_printf(&file, "x_0,y_0,dimension_id,local_id\r\n");

    xil_printf("Before entering loop.\r\n");

    for (uint32_t d = 0; d < D_max; d++) {

        DimensionPoints *dim = &dimension_points[d];

        for (uint32_t i = 0; i < dim->count; i++) {

            Waypoint *wp = &dim->points[i];

            // // Convert 192-bit kernel to hex string
            // char kernel_hex[49];  // 48 chars + null
            // for (int b = 0; b < 24; b++) {
            //     sprintf(&kernel_hex[b * 2],
            //             "%02X",
            //             wp->connectivity_192bit[b]);
            // }
            // kernel_hex[48] = '\0';

            // f_printf(&file,
            //          "%.4lf,%.4lf,%u,%u,%u,%u,%s\r\n",
            //          wp->x,
            //          wp->y,
            //          wp->dimension_id,
            //          wp->row_id,
            //          wp->local_id,
            //          wp->forward_connectivity,
            //          kernel_hex);

             f_printf(&file,"%.4lf,%.4lf,%u,%u\r\n", wp->x, wp->y, wp->dimension_id, wp->local_id);
                             }
    }

    f_close(&file);

    xil_printf("✔ Final waypoints exported\r\n");

    return 0;
}
