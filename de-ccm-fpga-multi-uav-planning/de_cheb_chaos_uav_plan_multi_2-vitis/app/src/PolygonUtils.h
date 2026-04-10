//  PolygonUtils.h

#ifndef POLYGON_UTILS_H
#define POLYGON_UTILS_H

#include "sampling.h"
#include <ff.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include "main.h"
#include <math.h>
#include <stdio.h>

#include "debug_tag.h"

// Conversion Utility
static inline uint16_t float_to_q12_4_ps(double f) {
    return (uint16_t)(f * 16.0);
}

int PointInPolygon(const Polygon2D *poly, double x, double y);

int PointInPolygon_DDR(
    double px,
    double py,
    const PolygonVertex *vertices,
    uint32_t start_index,
    uint32_t end_index   // exclusive
);

int LoadPolygonsFromCSV(
    FATFS *fatfs,
    const char *csv_path,
    Polygon2D *polygons,
    uint32_t max_polygons
);

int PoissonDiskSamplePolygons(
    Polygon2D *polygons,
    uint32_t num_polygons,
    double min_dist,
    uint32_t max_points,
    Point2D *out_samples
);

int PoissonDiskSampleFromDDR(
    PolygonVertex *vertices,
    uint32_t total_vertices,
    uint32_t total_geometries,
    double min_dist,
    uint32_t max_points,
    Point2D *out_samples
);

void MapWaypointsToPlFormat(
    AxisSlice *src_slices,      // Input AxisSlices
    uint32_t num_slices,        // Total dimensions generated
    CornerWaypoint *src_corners,// Input corner waypoints
    uint32_t total_corners,     // Total corners generated
    PS_Dimension *dims_out,     // PL Format Output
    PS_Waypoint *wpts_out,       // PL Format Output
    uint32_t max_points_per_dim
);

float get_dist(float x1, float y1, float x2, float y2);

void TopUpDimensionsWithPoisson(
    PS_Dimension *dims_out, 
    PS_Waypoint *wpts_out,
    double boundary_min_y,
    double boundary_max_y,
    PolygonVertex *obs_vertices,  // Added: Obstacle data
    PolygonRange *obs_ranges,    // Added: Range data
    uint32_t num_polygons        // Added: Total polygon count
);

bool IsPointInObstacle(
    float x, float y,
    PolygonVertex *vertices,
    PolygonRange *ranges,
    uint32_t num_polygons
);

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
);

void GeneratePlConnectivityStrings(
    PS_Dimension *dims_out,
    PS_Waypoint *wpts_out,
    uint32_t num_dims,
    PolygonVertex *obs_vertices,
    PolygonRange *obs_ranges,
    uint32_t num_polygons
);

void GeneratePlConnectivityStrings(
    PS_Dimension *dims_out,
    PS_Waypoint *wpts_out,
    uint32_t num_dims,
    PolygonVertex *obs_vertices,
    PolygonRange *obs_ranges,
    uint32_t num_polygons
);


#endif  //  POLYGON_UTILS_H