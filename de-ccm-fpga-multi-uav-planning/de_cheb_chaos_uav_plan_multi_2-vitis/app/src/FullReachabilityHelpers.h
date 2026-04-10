//  FullReachabilityHelpers.h

#ifndef FULL_REACHABILITY_HELPERS_H
#define FULL_REACHABILITY_HELPERS_H

#include "WaypointConstraintsHelpers.h"
#include "sampling.h"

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
);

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
);


#endif  //  FULL_REACHABILITY_HELPERS_H