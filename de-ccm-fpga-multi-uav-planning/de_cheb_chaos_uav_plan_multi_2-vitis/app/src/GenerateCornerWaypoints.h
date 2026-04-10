#ifndef GENERATE_CORNER_WAYPOINTS_H
#define GENERATE_CORNER_WAYPOINTS_H

#include "PolygonUtils.h"
#include <stdint.h>
#include <math.h>

uint32_t GenerateCornerWaypoints(
    PolygonVertex *vertices, 
    uint32_t total_vertices,
    CornerWaypoint *corners_out,
    uint32_t max_corners,
    int corner_offset
);

#endif  //  GENERATE_CORNER_WAYPOINTS_H