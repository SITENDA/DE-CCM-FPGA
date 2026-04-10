//  bin_file_to_ddr.h
#ifndef BIN_FILE_TO_DDR_H
#define BIN_FILE_TO_DDR_H

#include <ff.h>
#include <stdint.h>
#include "PolygonUtils.h"
#include "SearchSpacePoint_PS.h"
#include <stdio.h>
#include "init_selectors.h"
#include "dma_config.h"
#include "xil_cache.h"
#include "printers.h"
#include <xil_printf.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

void ListFilesOnSD(const TCHAR *path);

uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t len);

static inline uint64_t pack_init_word(
    InitSel_t sel,
    uint32_t addr,
    uint64_t payload)
{
    return ((payload & 0x1FFFFFFFFFFFFFFFULL) << 3) |
           ((uint64_t)addr << 3) |
           (uint64_t)sel;
}

uint32_t BuildWaypointInitStream(
    uint64_t *init_buf,
    SearchSpacePoint_PS *wpts,
    uint32_t num_waypoints);

int VerifyObstaclesBinFileContent(
    FIL *file,
    const char *filename,
    BYTE *buffer,
    uint32_t chunk_size,
    uint32_t max_file_size_bytes,
    uint32_t ddr_base_addr,
    unsigned int *num_vertices);

int RotateObstaclesFromCSV(
    const char *input_csv,
    const char *output_csv,
    const char *metadata_file,

    double start_x,
    double start_y,
    double target_x,
    double target_y,

    double *rotated_out_start_x,
    double *rotated_out_start_y,
    double *rotated_out_target_x,
    double *rotated_out_target_y);

int TranslateRotatedSpaceToLocalOrigin(
    const char *input_csv,
    const char *output_csv,
    const char *metadata_file,
    PolygonVertex *vertices_ddr, // Output: populated with translated vertices
    PolygonRange *ranges_ddr,   // Output: populated with geom boundaries
    uint32_t *total_vertices,
    uint32_t *total_geometries,
    double rotated_start_x, double rotated_start_y,
    double rotated_target_x, double rotated_target_y,
    double padding,
    double *local_start_x, double *local_start_y,
    double *local_target_x, double *local_target_y
);

void save_obstacle_metadata(
    const char *filename,
    uint32_t num_geometries,
    uint32_t total_vertices,
    uint32_t file_size,
    uint32_t crc_value
);

#endif  //  BIN_FILE_TO_DDR_H