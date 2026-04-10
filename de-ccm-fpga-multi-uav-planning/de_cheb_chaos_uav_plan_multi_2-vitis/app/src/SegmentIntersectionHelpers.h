//  SegmentIntersectionHelpers.h

#ifndef SEGMENT_INTERSECTION_HELPERS_H
#define SEGMENT_INTERSECTION_HELPERS_H

#include "PolygonUtils.h"
#include "sampling.h"
#include <math.h>



int Orientation(
    double ax, double ay,
    double bx, double by,
    double cx, double cy
);

int OnSegment(
    double ax, double ay,
    double bx, double by,
    double cx, double cy
);

int SegmentsIntersect(
    double p1x, double p1y,
    double q1x, double q1y,
    double p2x, double p2y,
    double q2x, double q2y
    );

int SegmentIntersectsPolygon(
    double x1, double y1,
    double x2, double y2,
    const Polygon2D *poly
);

int SegmentIntersectsPolygon_DDR(
    double x1, double y1,
    double x2, double y2,
    const PolygonVertex *vertices,
    uint32_t start_index,
    uint32_t end_index
);

int SegmentIsValid(
    double x1, double y1,
    double x2, double y2,
    const Polygon2D *obstacles,
    uint32_t num_obstacles
);

int SegmentIsValid_DDR(
    double x1, double y1,
    double x2, double y2,
    const PolygonVertex *vertices,
    const PolygonRange *ranges,
    uint32_t num_polygons);
                       

#endif  //  SEGMENT_INTERSECTION_HELPERS_H