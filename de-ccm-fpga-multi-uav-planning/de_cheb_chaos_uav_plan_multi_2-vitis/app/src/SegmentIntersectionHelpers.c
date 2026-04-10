//  SegmentIntersectionHelpers.c

#include "SegmentIntersectionHelpers.h"

int Orientation(
    double ax, double ay,
    double bx, double by,
    double cx, double cy
)
{
    double val = (by - ay)*(cx - bx) - (bx - ax)*(cy - by);
    if (fabs(val) < 1e-12) return 0;
    return (val > 0) ? 1 : 2;
}

int OnSegment(
    double ax, double ay,
    double bx, double by,
    double cx, double cy
    )
{
    if (bx <= fmax(ax, cx) && bx >= fmin(ax, cx) &&
        by <= fmax(ay, cy) && by >= fmin(ay, cy))
        return 1;
    return 0;
}

int SegmentsIntersect(
    double p1x, double p1y,
    double q1x, double q1y,
    double p2x, double p2y,
    double q2x, double q2y
    )
{
    int o1 = Orientation(p1x,p1y,q1x,q1y,p2x,p2y);
    int o2 = Orientation(p1x,p1y,q1x,q1y,q2x,q2y);
    int o3 = Orientation(p2x,p2y,q2x,q2y,p1x,p1y);
    int o4 = Orientation(p2x,p2y,q2x,q2y,q1x,q1y);

    if (o1 != o2 && o3 != o4) return 1;

    if (o1 == 0 && OnSegment(p1x,p1y,p2x,p2y,q1x,q1y)) return 1;
    if (o2 == 0 && OnSegment(p1x,p1y,q2x,q2y,q1x,q1y)) return 1;
    if (o3 == 0 && OnSegment(p2x,p2y,p1x,p1y,q2x,q2y)) return 1;
    if (o4 == 0 && OnSegment(p2x,p2y,q1x,q1y,q2x,q2y)) return 1;

    return 0;
}


int SegmentIntersectsPolygon(
    double x1, double y1,
    double x2, double y2,
    const Polygon2D *poly
)
{
    for (uint32_t i = 0; i < poly->vertex_count - 1; i++) {

        Point2D a = poly->vertices[i];
        Point2D b = poly->vertices[i+1];

        if (SegmentsIntersect(x1,y1,x2,y2,
                              a.x,a.y,b.x,b.y))
            return 1;
    }

    return 0;
}

int SegmentIntersectsPolygon_DDR(
    double x1, double y1,
    double x2, double y2,
    const PolygonVertex *vertices,
    uint32_t start_index,
    uint32_t end_index
)
{
    for (uint32_t i = start_index; i < end_index - 1; i++)
    {
        double ax = vertices[i].x;
        double ay = vertices[i].y;

        double bx = vertices[i+1].x;
        double by = vertices[i+1].y;

        if (SegmentsIntersect(x1,y1,x2,y2,
                              ax,ay,bx,by))
            return 1;
    }

    return 0;
}


int SegmentIsValid(
    double x1, double y1,
    double x2, double y2,
    const Polygon2D *obstacles,
    uint32_t num_obstacles
)
{
    for (uint32_t i = 0; i < num_obstacles; i++) {

        if (SegmentIntersectsPolygon(
                x1,y1,x2,y2,
                &obstacles[i]))
            return 0;
    }

    return 1;
}

/**
 * Checks if a line segment (x1, y1) to (x2, y2) is valid.
 * Returns 1 if valid (no intersection), 0 if it hits an obstacle.
 */
int SegmentIsValid_DDR(
    double x1, double y1,
    double x2, double y2,
    const PolygonVertex *vertices,
    const PolygonRange *ranges,
    uint32_t num_polygons)
{
    // Pre-calculate segment bounding box for fast rejection
    double seg_min_x = (x1 < x2) ? x1 : x2;
    double seg_max_x = (x1 > x2) ? x1 : x2;
    double seg_min_y = (y1 < y2) ? y1 : y2;
    double seg_max_y = (y1 > y2) ? y1 : y2;

    for (uint32_t p = 0; p < num_polygons; p++)
    {
        // 1. Fast Rejection: Check if segment BB overlaps obstacle BB
        if (seg_max_x < ranges[p].min_x || seg_min_x > ranges[p].max_x ||
            seg_max_y < ranges[p].min_y || seg_min_y > ranges[p].max_y)
        {
            continue; // No possible intersection
        }

        // 2. Map to new structure
        uint32_t start_idx = ranges[p].start_vertex_index;
        uint32_t end_idx   = start_idx + ranges[p].vertex_count;

        // 3. Precise Intersection Check
        // Note: SegmentIntersectsPolygon_DDR should be updated to take (start_idx, end_idx)
        if (SegmentIntersectsPolygon_DDR(
                x1, y1, x2, y2,
                vertices,
                start_idx,
                end_idx))
        {
            return 0; // Intersection detected
        }
    }

    return 1; // Segment is clear
}


