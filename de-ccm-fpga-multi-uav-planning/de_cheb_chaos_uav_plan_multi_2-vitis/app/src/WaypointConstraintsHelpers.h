//  WaypointConstraintsHelpers.h

#ifndef WAYPOINTS_CONSTRAINTS_HELPERS_H
#define WAYPOINTS_CONSTRAINTS_HELPERS_H

#include "sampling.h"
#include <ff.h>
#include <stdlib.h>
#include <math.h>
#include "PolygonUtils.h"
#include "SegmentIntersectionHelpers.h"

int LoadBoundaryFromCSV(
    FATFS *fatfs,
    const char *boundary_csv_path,
    double *min_x,
    double *min_y,
    double *max_x,
    double *max_y
);

double DistancePointToSegment(
    double px, double py,
    double x1, double y1,
    double x2, double y2
);

double Distance(
    double x1, double y1,
    double x2, double y2);

int IsPointValid(
    double x,
    double y,
    const Polygon2D *obstacles,
    uint32_t num_obstacles,
    double buffer_dist
);

int IsPointValid_DDR(
    double x,
    double y,
    const PolygonVertex *vertices,
    const PolygonRange *ranges,
    uint32_t num_polygons,
    double buffer_dist);

int ExportFinalWaypoints(
    const char *waypoints_path,
    uint32_t D_max,
    DimensionPoints *dimension_points
);

int ExportFinalWaypointsChunked(
    const char *base_name,
    uint32_t D_max,
    DimensionPoints *dimension_points
);

int AssignLocalIdsByForwardConnectivity_DDR(
    DimensionPoints *dimension_points,
    uint32_t D_max,

    const PolygonVertex *vertices,
    const PolygonRange *ranges,
    uint32_t num_polygons,

    double target_x,
    double target_y
);

int Build192BitConnectivity_DDR(
    DimensionPoints *dimension_points,
    uint32_t D_max,

    const PolygonVertex *vertices,
    const PolygonRange  *ranges,
    uint32_t num_polygons
);

#endif  //  WAYPOINTS_CONSTRAINTS_HELPERS_H