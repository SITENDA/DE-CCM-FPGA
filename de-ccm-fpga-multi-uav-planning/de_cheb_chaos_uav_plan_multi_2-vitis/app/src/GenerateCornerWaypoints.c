#include "GenerateCornerWaypoints.h"

uint32_t GenerateCornerWaypoints(
    PolygonVertex *vertices, 
    uint32_t total_vertices,
    CornerWaypoint *corners_out,
    uint32_t max_corners,
    int corner_offset
) {
    uint32_t corner_count = 0;
    uint32_t start_idx = 0;

    while (start_idx < total_vertices) {
        uint32_t current_geom = vertices[start_idx].geom_id;
        uint32_t end_idx = start_idx;
        while (end_idx < total_vertices && vertices[end_idx].geom_id == current_geom) {
            end_idx++;
        }
        
        uint32_t num_v = end_idx - start_idx;

        // Skip non-polygons
        if (num_v < 3 || vertices[start_idx].geom_type != 0) {
            start_idx = end_idx;
            continue;
        }

        // --- FIX: Check if the polygon is closed (V_start == V_end) ---
        uint32_t actual_v_count = num_v;
        double dist_start_end = sqrt(pow(vertices[start_idx].x - vertices[end_idx-1].x, 2) + 
                                     pow(vertices[start_idx].y - vertices[end_idx-1].y, 2));
        
        // If the last point is the same as the first, we process only (num_v - 1) vertices
        if (dist_start_end < 1e-6) {
            actual_v_count = num_v - 1;
        }

        for (uint32_t i = 0; i < actual_v_count; i++) {
            if (corner_count >= max_corners) break;

            uint32_t curr = start_idx + i;
            // Neighbors must wrap within the 'actual' unique vertices
            uint32_t prev = start_idx + ((i + actual_v_count - 1) % actual_v_count);
            uint32_t next = start_idx + ((i + 1) % actual_v_count);

            double dx1 = vertices[prev].x - vertices[curr].x;
            double dy1 = vertices[prev].y - vertices[curr].y;
            double dx2 = vertices[next].x - vertices[curr].x;
            double dy2 = vertices[next].y - vertices[curr].y;

            double len1 = sqrt(dx1*dx1 + dy1*dy1);
            double len2 = sqrt(dx2*dx2 + dy2*dy2);
            
            if (len1 < 1e-6 || len2 < 1e-6) continue;

            dx1 /= len1; dy1 /= len1;
            dx2 /= len2; dy2 /= len2;

            double bx = dx1 + dx2;
            double by = dy1 + dy2;
            double blen = sqrt(bx*bx + by*by);

            if (blen < 1e-6) {
                bx = -dy1;
                by = dx1;
            } else {
                bx /= blen;
                by /= blen;
            }

            double cross = (dx1 * dy2) - (dy1 * dx2);
            
            // Move outward: flip if cross > 0 (convex angle in CCW winding)
            if (cross > 0) {
                bx = -bx;
                by = -by;
            }

            corners_out[corner_count].x = vertices[curr].x + (bx * corner_offset);
            corners_out[corner_count].y = vertices[curr].y + (by * corner_offset);
            corners_out[corner_count].parent_geom_id = current_geom;
            corners_out[corner_count].vertex_id = vertices[curr].vertex_id;

            corner_count++;
        }
        start_idx = end_idx;
    }
    return corner_count;
}