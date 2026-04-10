#ifndef EXPORT_TO_CSV_H
#define EXPORT_TO_CSV_H

#include <ff.h>

#include "GenerateCornerWaypoints.h"
#include "globals.h"
#include "globals.h"
#include "printers.h"
#include "PolygonUtils.h"

int export_to_csv(unsigned int num_dimensions);

int ExportAllWaypointsToCSV(
    const char *filename,
    PS_Waypoint *wpts,
    uint32_t num_dims
);

int ExportDimensionMetadataToCSV(
    const char *filename,
    PS_Dimension *dims,
    uint32_t num_dims
);

void ExportTestPathsToCSV(
    const char *filename,
    PS_Waypoint *wpts_out,
    uint32_t num_dims,
    int num_individuals
);

void save_run_metadata(
    const char *filename,
    u32 time_seed,
    float start_x,
    float start_y,
    float target_x,
    float target_y,
    int num_dimensions,
    uint32_t total_init_words,
    double T0_equivalent,
    uint64_t elapsed_cycles,
    double elapsed_time,
    double normalized_time
);

void build_run_paths(int pop_size, int run_id);

#endif  //    EXPORT_TO_CSV_H