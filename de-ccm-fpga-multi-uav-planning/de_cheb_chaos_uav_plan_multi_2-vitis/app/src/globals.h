#ifndef GLOBALS_H
#define GLOBALS_H

#include "main.h"
#include "xaxidma.h"
#include "ff.h"

/************************** Variable Declarations ****************************/

/*
 * Device instance definitions
 */
extern XAxiDma AxiDma;

/*
 * Buffer for transmit packet. Must be properly aligned to be used by DMA.
 */
extern u128_word *Tx128;

/* --------------------------------------------------------------------------
 * Global Variables
 * -------------------------------------------------------------------------- */
extern FIL file;
extern FIL obsfile;
extern FATFS fatfs;

extern char WptsFileName[128];
extern char obsFileName[128];

extern BYTE buffer[CHUNK_SIZE] __attribute__((aligned(64)));

extern u8 DestinationAddress[8 * 1024] __attribute__((aligned(32)));
extern u8 SourceAddress[8 * 1024] __attribute__((aligned(32)));

extern char TestFileName[128];
extern char *SD_File;

/************************** Global Large Buffers ****************************/

extern DimensionPoints *dimension_points;
extern PolygonVertex *g_polygon_vertices;

extern uint32_t g_total_vertices;
extern uint32_t g_total_geometries;

extern PolygonRange g_polygon_ranges[MAX_POLYGONS];
extern uint32_t g_num_polygons;

extern CornerWaypoint g_corner_waypoints[MAX_VERTICES];
extern uint32_t g_num_corners;

extern AxisSlice dimensions[MAX_DIMENSIONS];



/*
 * PL-formatted arrays to be sent via DMA
 */
extern PS_Waypoint  g_pl_waypoints[MAX_WAYPOINTS];
extern PS_Dimension g_pl_dimensions[MAX_DIMENSIONS];

/* --------------------------------------------------------------------------
 * File Names (8.3 format ONLY — FatFs safe)
 * -------------------------------------------------------------------------- */

extern char CHAOTIC_FILENAME[128];
extern char PATH_TEST_CSV[128];

extern char OBS_REC_CSV[128];
extern char OBS_ROT_CSV[128];
extern char OBS_ROT_BIN[128];
extern char ROT_META[128];
extern char OBS_META[128];

extern char OBS_LOC_CSV[128];
extern char OBS_LOC_BIN[128];
extern char LOC_META[128];

extern char LOC_BOUNDS_CSV[128];
extern char LOC_BOUNDS_BIN[128];

extern char DIM_LOC_CSV[128];
extern char ROW_LOC_CSV[128];

extern char SEARCH_SPACE_CSV[128];
extern char SEARCH_SPACE_META[128];

extern char FINAL_WPTS_CSV[128];
extern char FINAL_DIMS_CSV[128];

extern char CORNERS_LOC_CSV[128];

extern char RUN_META[128];

extern char RESULTS_CSV[128];

/* --------------------------------------------------------------------------
 * Start / Goal / Boundary Variables
 * -------------------------------------------------------------------------- */
extern float start_x;
extern float start_y;
extern float target_x;
extern float target_y;

extern double global_start_x;
extern double global_start_y;
extern double global_target_x;
extern double global_target_y;

extern double rotated_start_x;
extern double rotated_start_y;
extern double rotated_target_x;
extern double rotated_target_y;

extern double local_start_x;
extern double local_start_y;
extern double local_target_x;
extern double local_target_y;

extern double boundary_min_x;
extern double boundary_min_y;
extern double boundary_max_x;
extern double boundary_max_y;

extern uint32_t dim_offsets[MAX_DIMENSIONS];

extern uint8_t last_genes[MAX_DIMENSIONS];
extern int last_num_dims;
extern u16 last_gen_id;

#endif // GLOBALS_H