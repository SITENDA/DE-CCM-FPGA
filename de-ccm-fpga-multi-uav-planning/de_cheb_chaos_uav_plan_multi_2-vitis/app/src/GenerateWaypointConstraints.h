//  GenerateWaypointConstraints.h
#ifndef GENERATE_WAYPOINT_CONSTRAINTS_H
#define GENERATE_WAYPOINT_CONSTRAINTS_H

#include "WaypointConstraintsHelpers.h"
#include "sampling.h"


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
);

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
);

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
);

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
);

void EnforceStartConnectivity(
    double start_x,
    double start_y,
    uint32_t points_per_dim,

    const PolygonVertex *vertices,
    const PolygonRange  *ranges,
    uint32_t num_polygons,

    DimensionPoints *first
);

void EnforceTargetConnectivity(
    double target_x,
    double target_y,
    uint32_t points_per_dim,

    const PolygonVertex *vertices,
    const PolygonRange  *ranges,
    uint32_t num_polygons,

    DimensionPoints *last
);

void BuildPolygonRanges(
    const PolygonVertex *vertices,
    uint32_t total_vertices,
    PolygonRange *ranges,
    uint32_t *num_polygons_out);

#endif  //  GENERATE_WAYPOINT_CONSTRAINTS_H