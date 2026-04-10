//  FullReachabilityHelpers.c

#include "FullReachabilityHelpers.h"

int GenerateValidPointInSlice_DDR(
    uint32_t d,
    AxisSlice *dimensions,
    double min_y,
    double max_y,

    const PolygonVertex *vertices,
    const PolygonRange  *ranges,
    uint32_t num_polygons,

    double start_x,
    double start_y,
    double target_x,
    double target_y,

    int require_start,
    int require_target,

    Waypoint *forward_candidates,
    uint32_t forward_count,

    Waypoint *out_point
)
{
    double xl = dimensions[d].min;
    double xr = dimensions[d].max;

    for (int attempt = 0; attempt < 50; attempt++) {

        double x = xl + ((double)rand() / RAND_MAX) * (xr - xl);
        double y = min_y + ((double)rand() / RAND_MAX) * (max_y - min_y);

        // 1️⃣ Must be valid location
        if (!IsPointValid_DDR(
                x, y,
                vertices,
                ranges,
                num_polygons,
                2.0))
            continue;

        // 2️⃣ Target connectivity
        if (require_target) {

            if (!SegmentIsValid_DDR(
                    x, y,
                    target_x, target_y,
                    vertices,
                    ranges,
                    num_polygons))
                continue;
        }

        // 3️⃣ Forward connectivity
        if (forward_candidates != NULL &&
            forward_count > 0)
        {
            int connected = 0;

            for (uint32_t i = 0; i < forward_count; i++) {

                if (SegmentIsValid_DDR(
                        x, y,
                        forward_candidates[i].x,
                        forward_candidates[i].y,
                        vertices,
                        ranges,
                        num_polygons))
                {
                    connected = 1;
                    break;
                }
            }

            if (!connected)
                continue;
        }

        // 4️⃣ Start connectivity
        if (require_start) {

            if (!SegmentIsValid_DDR(
                    start_x, start_y,
                    x, y,
                    vertices,
                    ranges,
                    num_polygons))
                continue;
        }

        // ✅ VALID POINT FOUND
        out_point->x = x;
        out_point->y = y;
        out_point->dimension_id = d;

        return 1;
    }

    return 0;
}

int EnforceFullReachability_DDR(
    AxisSlice *dimensions,
    uint32_t D_max,
    uint32_t points_per_dim,

    double min_y,
    double max_y,

    const PolygonVertex *vertices,
    const PolygonRange  *ranges,
    uint32_t num_polygons,

    double start_x,
    double start_y,
    double target_x,
    double target_y,

    uint32_t max_attempts_per_dim,

    DimensionPoints *dimension_points
)
{
    for (int d = (int)D_max - 1; d >= 0; d--) {

        DimensionPoints *curr = &dimension_points[d];
        uint32_t attempts = 0;

        while (1) {

            Waypoint valid[MAX_POINTS_PER_DIM];
            uint32_t valid_count = 0;

            // =====================================================
            // FINAL DIMENSION → must connect to target
            // =====================================================
            if (d == (int)D_max - 1) {

                for (uint32_t i = 0; i < curr->count; i++) {

                    Waypoint *wp = &curr->points[i];

                    if (SegmentIsValid_DDR(
                            wp->x, wp->y,
                            target_x, target_y,
                            vertices,
                            ranges,
                            num_polygons))
                    {
                        valid[valid_count++] = *wp;
                    }
                }

                curr->count = valid_count;
                for (uint32_t i = 0; i < valid_count; i++)
                    curr->points[i] = valid[i];

                while (curr->count < points_per_dim &&
                       attempts < max_attempts_per_dim)
                {
                    Waypoint new_wp;

                    if (GenerateValidPointInSlice_DDR(
                            d,
                            dimensions,
                            min_y,
                            max_y,
                            vertices,
                            ranges,
                            num_polygons,
                            start_x,
                            start_y,
                            target_x,
                            target_y,
                            0,
                            1,
                            NULL,
                            0,
                            &new_wp))
                    {
                        curr->points[curr->count++] = new_wp;
                    }

                    attempts++;
                }
            }

            // =====================================================
            // INTERMEDIATE DIMENSIONS
            // =====================================================
            else {

                DimensionPoints *next = &dimension_points[d + 1];

                for (uint32_t i = 0; i < curr->count; i++) {

                    Waypoint *wp = &curr->points[i];
                    int connected = 0;

                    for (uint32_t j = 0; j < next->count; j++) {

                        if (SegmentIsValid_DDR(
                                wp->x, wp->y,
                                next->points[j].x,
                                next->points[j].y,
                                vertices,
                                ranges,
                                num_polygons))
                        {
                            connected = 1;
                            break;
                        }
                    }

                    if (connected)
                        valid[valid_count++] = *wp;
                }

                curr->count = valid_count;
                for (uint32_t i = 0; i < valid_count; i++)
                    curr->points[i] = valid[i];

                while (curr->count < points_per_dim &&
                       attempts < max_attempts_per_dim)
                {
                    Waypoint new_wp;
                    int require_start = (d == 0);

                    if (GenerateValidPointInSlice_DDR(
                            d,
                            dimensions,
                            min_y,
                            max_y,
                            vertices,
                            ranges,
                            num_polygons,
                            start_x,
                            start_y,
                            target_x,
                            target_y,
                            require_start,
                            0,
                            next->points,
                            next->count,
                            &new_wp))
                    {
                        curr->points[curr->count++] = new_wp;
                    }

                    attempts++;
                }
            }

            if (curr->count >= points_per_dim)
                break;

            if (attempts >= max_attempts_per_dim) {
                xil_printf("⚠️ Dim %d could not be fully repaired\r\n", d);
                break;
            }
        }

        if (curr->count > points_per_dim)
            curr->count = points_per_dim;

        xil_printf("✔ Full reachability enforced Dim %d → %d pts\r\n",
                   d, curr->count);
    }

    return 0;
}



