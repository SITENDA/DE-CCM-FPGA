//  GenerateWaypointConstraints.c
#include "GenerateWaypointConstraints.h"
#include <xil_printf.h>

void GenerateInitialPointsPerDimension(
    AxisSlice *dimensions,
    uint32_t num_dimensions,
    uint32_t points_per_dim,
    double min_y,
    double max_y,

    const PolygonVertex *vertices,
    const PolygonRange  *ranges,
    uint32_t num_polygons,

    DimensionPoints *dimension_points_out
)
{
    srand(12345);

    for (uint32_t d = 0; d < num_dimensions; d++)
    {
        double xl = dimensions[d].min;
        double xr = dimensions[d].max;

        dimension_points_out[d].dimension_id = d;
        dimension_points_out[d].count = 0;

        uint32_t attempts = 0;
        uint32_t max_attempts = points_per_dim * 100;

        while (dimension_points_out[d].count < points_per_dim &&
               attempts < max_attempts)
        {
            attempts++;

            double x = xl + ((double)rand() / RAND_MAX) * (xr - xl);
            double y = min_y + ((double)rand() / RAND_MAX) * (max_y - min_y);

            if (!IsPointValid_DDR(
                    x, y,
                    vertices, ranges, num_polygons,
                    2.0))
                continue;

            int too_close = 0;

            for (uint32_t i = 0; i < dimension_points_out[d].count; i++)
            {
                double dx = x - dimension_points_out[d].points[i].x;
                double dy = y - dimension_points_out[d].points[i].y;

                if ((dx*dx + dy*dy) < 25.0)
                {
                    too_close = 1;
                    break;
                }
            }

            if (too_close)
                continue;

            Waypoint *wp =
                &dimension_points_out[d].points[
                    dimension_points_out[d].count];

            wp->x = x;
            wp->y = y;
            wp->dimension_id = d;

            dimension_points_out[d].count++;
        }
    }
}

void EnforceForwardConnectivity(
    AxisSlice *dimensions,
    uint32_t num_dimensions,
    uint32_t points_per_dim,
    double min_y,
    double max_y,

    const PolygonVertex *vertices,
    const PolygonRange  *ranges,
    uint32_t num_polygons,

    DimensionPoints *dimension_points_out
)
{
    for (uint32_t d = 0; d < num_dimensions - 1; d++)
    {
        DimensionPoints *curr = &dimension_points_out[d];
        DimensionPoints *next = &dimension_points_out[d+1];

        Waypoint valid_points[MAX_POINTS_PER_DIM];
        uint32_t valid_count = 0;

        for (uint32_t i = 0; i < curr->count; i++)
        {
            Waypoint *p_curr = &curr->points[i];
            int connected = 0;

            for (uint32_t j = 0; j < next->count; j++)
            {
                Waypoint *p_next = &next->points[j];

                if (SegmentIsValid_DDR(
                        p_curr->x, p_curr->y,
                        p_next->x, p_next->y,
                        vertices, ranges, num_polygons))
                {
                    connected = 1;
                    break;
                }
            }

            if (connected)
                valid_points[valid_count++] = *p_curr;
        }

        curr->count = valid_count;

        for (uint32_t k = 0; k < valid_count; k++)
            curr->points[k] = valid_points[k];

        RefillDimensionIfNeeded(
            d, dimensions, points_per_dim,
            min_y, max_y,
            vertices, ranges, num_polygons,
            curr
        );

        xil_printf("Connectivity enforced Dim %d -> %d pts\r\n",
                   d, curr->count);
    }
}

void RefillDimensionIfNeeded(
    uint32_t d,
    AxisSlice *dimensions,
    uint32_t points_per_dim,
    double min_y,
    double max_y,

    const PolygonVertex *vertices,
    const PolygonRange  *ranges,
    uint32_t num_polygons,

    DimensionPoints *curr
)
{
    uint32_t refill_attempts = 0;
    uint32_t refill_max = points_per_dim * 200;

    while (curr->count < points_per_dim &&
           refill_attempts < refill_max)
    {
        refill_attempts++;

        double xl = dimensions[d].min;
        double xr = dimensions[d].max;
        double x_mid = 0.5 * (xl + xr);

        double y_rand =
            min_y + ((double)rand()/RAND_MAX) * (max_y - min_y);

        if (!IsPointValid_DDR(
                x_mid, y_rand,
                vertices, ranges, num_polygons,
                2.0))
            continue;

        Waypoint *wp = &curr->points[curr->count];

        wp->x = x_mid;
        wp->y = y_rand;
        wp->dimension_id = d;

        curr->count++;
    }

    if (curr->count > points_per_dim)
        curr->count = points_per_dim;
}


void EnforceStartConnectivity(
    double start_x,
    double start_y,
    uint32_t points_per_dim,

    const PolygonVertex *vertices,
    const PolygonRange  *ranges,
    uint32_t num_polygons,

    DimensionPoints *first
)
{
    Waypoint valid[MAX_POINTS_PER_DIM];
    uint32_t count = 0;

    for (uint32_t i = 0; i < first->count; i++)
    {
        Waypoint *wp = &first->points[i];

        if (SegmentIsValid_DDR(
                start_x, start_y,
                wp->x, wp->y,
                vertices, ranges, num_polygons))
        {
            valid[count++] = *wp;
        }
    }

    first->count = count;

    for (uint32_t i = 0; i < count; i++)
        first->points[i] = valid[i];

    if (first->count > points_per_dim)
        first->count = points_per_dim;
}

void EnforceTargetConnectivity(
    double target_x,
    double target_y,
    uint32_t points_per_dim,

    const PolygonVertex *vertices,
    const PolygonRange  *ranges,
    uint32_t num_polygons,

    DimensionPoints *last
)
{
    Waypoint valid[MAX_POINTS_PER_DIM];
    uint32_t count = 0;

    for (uint32_t i = 0; i < last->count; i++)
    {
        Waypoint *wp = &last->points[i];

        if (SegmentIsValid_DDR(
                wp->x, wp->y,
                target_x, target_y,
                vertices, ranges, num_polygons))
        {
            valid[count++] = *wp;
        }
    }

    last->count = count;

    for (uint32_t i = 0; i < count; i++)
        last->points[i] = valid[i];

    if (last->count > points_per_dim)
        last->count = points_per_dim;
}


void BuildPolygonRanges(
    const PolygonVertex *vertices,
    uint32_t total_vertices,
    PolygonRange *ranges,
    uint32_t *num_polygons_out)
{
    if (total_vertices == 0) {
        *num_polygons_out = 0;
        return;
    }

    uint32_t poly_count = 0;
    uint32_t start_idx = 0;

    // Initialize the first polygon's bounding box
    double cur_min_x = vertices[0].x;
    double cur_max_x = vertices[0].x;
    double cur_min_y = vertices[0].y;
    double cur_max_y = vertices[0].y;

    for (uint32_t i = 1; i <= total_vertices; i++)
    {
        // Check if we've reached the end of the array OR the start of a new geom_id
        if (i == total_vertices || vertices[i].geom_id != vertices[start_idx].geom_id)
        {
            // Finalize the current range
            ranges[poly_count].geom_id = vertices[start_idx].geom_id;
            ranges[poly_count].start_vertex_index = start_idx;
            ranges[poly_count].vertex_count = i - start_idx;
            
            // Assign calculated bounding box
            ranges[poly_count].min_x = cur_min_x;
            ranges[poly_count].max_x = cur_max_x;
            ranges[poly_count].min_y = cur_min_y;
            ranges[poly_count].max_y = cur_max_y;

            poly_count++;
            
            // Start a new geometry if not at the end
            if (i < total_vertices) {
                start_idx = i;
                cur_min_x = cur_max_x = vertices[i].x;
                cur_min_y = cur_max_y = vertices[i].y;
            }
        }
        else
        {
            // Still in the same geometry: update the bounding box
            if (vertices[i].x < cur_min_x) cur_min_x = vertices[i].x;
            if (vertices[i].x > cur_max_x) cur_max_x = vertices[i].x;
            if (vertices[i].y < cur_min_y) cur_min_y = vertices[i].y;
            if (vertices[i].y > cur_max_y) cur_max_y = vertices[i].y;
        }
    }

    *num_polygons_out = poly_count;
    xil_printf("✅ Built %u polygon ranges with bounding box metadata.\r\n", poly_count);
}


int GenerateWaypointConstraints(
    AxisSlice *dimensions,
    uint32_t num_dimensions,
    uint32_t points_per_dim,

    double min_y,
    double max_y,

    double start_x,
    double start_y,
    double target_x,
    double target_y,

    const PolygonVertex *vertices,
    const PolygonRange *ranges,
    uint32_t num_polygons,

    DimensionPoints *dimension_points_out
)
{

    srand(12345);  // deterministic sampling

    for (uint32_t d = 0; d < num_dimensions; d++) {


        double xl = dimensions[d].min;
        double xr = dimensions[d].max;

        dimension_points_out[d].dimension_id = d;
        dimension_points_out[d].count = 0;

        uint32_t remaining = points_per_dim;

        uint32_t attempts = 0;
        uint32_t max_attempts = points_per_dim * 100;


        while (dimension_points_out[d].count < remaining && attempts < max_attempts)
        {
            attempts++;

            double x = xl + ((double)rand() / RAND_MAX) * (xr - xl);
            double y = min_y + ((double)rand() / RAND_MAX) * (max_y - min_y);

            if (!IsPointValid_DDR(x, y, vertices, ranges, num_polygons, 2.0))
            {
                continue;
            }

            int too_close = 0;

            for (uint32_t i = 0; i < dimension_points_out[d].count; i++)
            {
                double dx = x - dimension_points_out[d].points[i].x;
                double dy = y - dimension_points_out[d].points[i].y;

                if ((dx*dx + dy*dy) < 25.0) {
                    too_close = 1;
                    break;
                }
            }

            if (too_close)
                continue;

            Waypoint *wp =
                &dimension_points_out[d].points[
                    dimension_points_out[d].count];

            wp->x = x;
            wp->y = y;
            wp->dimension_id = d;

            dimension_points_out[d].count++;
        }



        // xil_printf("Attempts used: %u\n", attempts);
        // xil_printf("Dim %d -> %d pts\r\n", d, dimension_points_out[d].count);
    
    }

    // =====================================================
    // 3️⃣ Enforce Forward Connectivity
    // =====================================================

    for (uint32_t d = 0; d < num_dimensions - 1; d++) {

        DimensionPoints *curr = &dimension_points_out[d];
        DimensionPoints *next = &dimension_points_out[d+1];

        Waypoint valid_points[MAX_POINTS_PER_DIM];
        uint32_t valid_count = 0;

        for (uint32_t i = 0; i < curr->count; i++) {

            Waypoint *p_curr = &curr->points[i];
            int connected = 0;

            for (uint32_t j = 0; j < next->count; j++) {

                Waypoint *p_next = &next->points[j];

                if (SegmentIsValid_DDR(p_curr->x,p_curr->y,p_next->x, p_next->y, vertices, ranges, num_polygons))
                {
                    connected = 1;
                    break;
                }
            }

            if (connected) {
                valid_points[valid_count++] = *p_curr;
            }
        }

        // Replace with pruned points
        curr->count = valid_count;
        for (uint32_t k = 0; k < valid_count; k++)
            curr->points[k] = valid_points[k];

        // =====================================================
        // Refill if needed
        // =====================================================
        uint32_t refill_attempts = 0;
        uint32_t refill_max = points_per_dim * 200;

        while (curr->count < points_per_dim &&
        refill_attempts < refill_max) {

            refill_attempts++;

            double xl = dimensions[d].min;
            double xr = dimensions[d].max;
            double x_mid = 0.5 * (xl + xr);

            double y_rand = min_y +
                ((double)rand()/RAND_MAX) * (max_y - min_y);
            
            if(IsPointValid_DDR(x_mid, y_rand, vertices, ranges, num_polygons, 2.0))
                continue;

            Waypoint *wp =
                &curr->points[curr->count];

            wp->x = x_mid;
            wp->y = y_rand;
            wp->dimension_id = d;

            curr->count++;
        }

        if (refill_attempts >= refill_max) {
            xil_printf("⚠ Refill limit reached in dim %d\r\n", d);
        }

        // Strict clamp
        if (curr->count > points_per_dim)
            curr->count = points_per_dim;

        xil_printf("Connectivity enforced Dim %d -> %d pts\r\n", d, curr->count);
    }

    // =====================================================
    // 4️⃣ Start / Target Dimension Enforcement
    // =====================================================

    // ---------------------------
    // START dimension (0)
    // ---------------------------

    DimensionPoints *first = &dimension_points_out[0];

    Waypoint start_valid[MAX_POINTS_PER_DIM];
    uint32_t start_count = 0;

    for (uint32_t i = 0; i < first->count; i++) {

        Waypoint *wp = &first->points[i];

        if (SegmentIsValid_DDR(start_x,start_y,wp->x, wp->y, 
                vertices, ranges, num_polygons))
                {
                    start_valid[start_count++] = *wp;
                }
    }

    // Replace with filtered
    first->count = start_count;
    for (uint32_t i = 0; i < start_count; i++)
        first->points[i] = start_valid[i];

    if (first->count > points_per_dim)
        first->count = points_per_dim;

    xil_printf("Start enforcement Dim 0 -> %d pts\r\n",
            first->count);


    // ---------------------------
    // TARGET dimension (num_dimensions-1)
    // ---------------------------

    DimensionPoints *last =
        &dimension_points_out[num_dimensions - 1];

    Waypoint target_valid[MAX_POINTS_PER_DIM];
    uint32_t target_count = 0;

    for (uint32_t i = 0; i < last->count; i++) {

        Waypoint *wp = &last->points[i];

        if (SegmentIsValid_DDR(wp->x, wp->y,target_x, target_y, vertices, ranges, num_polygons))
        {
            target_valid[target_count++] = *wp;
        }
    }

    // Replace with filtered
    last->count = target_count;
    for (uint32_t i = 0; i < target_count; i++)
        last->points[i] = target_valid[i];

    if (last->count > points_per_dim)
        last->count = points_per_dim;

    xil_printf("Target enforcement Dim %d -> %d pts\r\n", num_dimensions - 1, last->count);

    return 0;
}
