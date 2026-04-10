#include "globals.h"

/************************** Variable Definitions ****************************/

/*
 * Device instance definitions
 */
XAxiDma AxiDma;

/*
 * Buffer for transmit packet. Must be properly aligned to be used by DMA.
 */
u128_word *Tx128 = (u128_word *)TX_BUFFER_BASE;

/* --------------------------------------------------------------------------
 * Global Variables
 * -------------------------------------------------------------------------- */
FIL file;
FIL obsfile;
FATFS fatfs;

char WptsFileName[128] = "WPTS.BIN";
char obsFileName[128]  = "OBS.BIN";

BYTE buffer[CHUNK_SIZE] __attribute__((aligned(64)));

u8 DestinationAddress[8 * 1024] __attribute__((aligned(32)));
u8 SourceAddress[8 * 1024] __attribute__((aligned(32)));

char TestFileName[128] = "Test_SD1.bin";
char *SD_File = 0;

/************************** Global Large Buffers ****************************/

DimensionPoints *dimension_points =
    (DimensionPoints *)DIMENSION_POINTS_DDR_BASE;

PolygonVertex *g_polygon_vertices =
    (PolygonVertex *)OBSTACLES_DDR_BASE;

uint32_t g_total_vertices = 0;
uint32_t g_total_geometries = 0;

PolygonRange g_polygon_ranges[MAX_POLYGONS];
uint32_t g_num_polygons = 0;

CornerWaypoint g_corner_waypoints[MAX_VERTICES];
uint32_t g_num_corners = 0;

AxisSlice dimensions[MAX_DIMENSIONS];
/*
 * PL-formatted arrays to be sent via DMA
 */
PS_Waypoint  g_pl_waypoints[MAX_WAYPOINTS];
PS_Dimension g_pl_dimensions[MAX_DIMENSIONS];

/* --------------------------------------------------------------------------
 * File Names (8.3 format ONLY — FatFs safe)
 * -------------------------------------------------------------------------- */
char CHAOTIC_FILENAME[128];
char PATH_TEST_CSV[128];

char OBS_REC_CSV[128];
char OBS_ROT_CSV[128];
char OBS_ROT_BIN[128];
char ROT_META[128];
char OBS_META[128];

char OBS_LOC_CSV[128];
char OBS_LOC_BIN[128];
char LOC_META[128];

char LOC_BOUNDS_CSV[128];
char LOC_BOUNDS_BIN[128];

char DIM_LOC_CSV[128];
char ROW_LOC_CSV[128];

char SEARCH_SPACE_CSV[128];
char SEARCH_SPACE_META[128];

char FINAL_WPTS_CSV[128];
char FINAL_DIMS_CSV[128];

char CORNERS_LOC_CSV[128];

char RUN_META[128];

char RESULTS_CSV[128];

/* --------------------------------------------------------------------------
 * Start / Goal / Boundary Variables
 * -------------------------------------------------------------------------- */
float start_x  = 42.8682f;
float start_y  = 533.2134f;
float target_x = 2906.4324f;
float target_y = 533.2134f;

double global_start_x  = 1.33696e7;
double global_start_y  = 4.3006e6;
double global_target_x = 1.33724e7;
double global_target_y = 4.3012e6;

double rotated_start_x  = 0.0;
double rotated_start_y  = 0.0;
double rotated_target_x = 0.0;
double rotated_target_y = 0.0;

double local_start_x  = 0.0;
double local_start_y  = 0.0;
double local_target_x = 0.0;
double local_target_y = 0.0;

double boundary_min_x = 0.0;
double boundary_min_y = 0.0;
double boundary_max_x = 0.0;
double boundary_max_y = 0.0;

uint32_t dim_offsets[MAX_DIMENSIONS];

uint8_t last_genes[MAX_DIMENSIONS];
int last_num_dims;
u16 last_gen_id = 0;