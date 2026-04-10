#ifndef PACK_DATA_H
#define PACK_DATA_H

#include "ChaosSequenceStruct_PS.h"
#include "PolygonUtils.h"
#include "chebyshev_chaos_generator.h"
#include "globals.h"
#include "main.h"
#include "uav_de_ip_regs.h"

int PackData(u32 time_seed, unsigned int num_dimensions, uint32_t* total_init_words, uint32_t* total_init_bytes);


// void PackWaypointsToStream(PS_Waypoint *g_pl_waypoints, uint32_t total_wpts, u128_word *init_stream_ptr, uint32_t *total_words);

void PackWaypointsToStream_ByDimension(
    PS_Dimension *dims,
    PS_Waypoint *wpts,
    uint32_t num_dims,
    u128_word *init_stream_ptr,
    uint32_t *total_words);

void MaskToIndices(uint32_t mask, uint8_t *indices_160bit, uint8_t *count_out);

#endif  //  PACK_DATA_H