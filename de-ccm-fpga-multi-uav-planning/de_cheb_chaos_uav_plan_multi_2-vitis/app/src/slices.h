#ifndef SLICES_H
#define SLICES_H

#include "GenerateCornerWaypoints.h"
#include "PolygonUtils.h"
#include <ff.h>
#include <stdint.h>
#include "printers.h"
#include <stdio.h>
#include <stdlib.h> // For qsort
#include "main.h"

int PartitionIntervalEvenly(
    double interval_min,
    double interval_max,
    uint32_t slice_count,
    AxisSlice *slices_out
);

int FindRotatedRectangularBoundaryFromDDR(
    FATFS *fatfs,
    PolygonVertex *vertices,
    uint32_t total_vertices,
    const char *output_csv,
    const char *output_bin,
    double padding,
    double *out_min_x,
    double *out_min_y,
    double *out_max_x,
    double *out_max_y
);

int GenerateHorizontalSlicesFromBoundary(
    double min_y,
    double max_y,
    uint32_t slice_count,
    AxisSlice *rows_out
);

uint16_t CalculateDimensionFreeRatio(
    double slice_x_min,
    double slice_x_max,
    double boundary_y_min,
    double boundary_y_max,
    PolygonVertex *vertices,
    uint32_t total_vertices
);

int compareWaypointsX(const void *a, const void *b);

int PartitionDimensionsByWaypoints(
    double boundary_min_x,
    double boundary_max_x,
    CornerWaypoint *corners,
    uint32_t corner_count,
    AxisSlice *slices_out,
    uint32_t max_slices
);

#endif  //  SLICES_H