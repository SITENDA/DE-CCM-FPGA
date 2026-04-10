#ifndef SEARCH_SPACE_POINT_PS_H
#define SEARCH_SPACE_POINT_PS_H

#include <stdint.h>
#include "debug_tag.h"
/**
 * SearchSpacePoint_PS
 * -------------------
 * Matches HLS ap_uint<128> and Python bit-packing.
 * Size: 16 Bytes. 
 * We use an array of uint32_t to maintain alignment and ease of bitwise access.
 */


typedef struct {
    uint32_t data[4];   // 128-bit total
} SearchSpacePoint_PS;


// Helper macros to extract fields for PS-side debugging/logging
// These match the Python: packed_val |= (dim_id << 89)
#define GET_X0(p)          (*(float*)(&(p).data[0]))
#define GET_Y0(p)          (*(float*)(&(p).data[1]))

#define GET_CONNECTIVITY(p)   ((uint32_t)((p).data[2] & 0x01FFFFFF))

#define GET_DIM_ID(p) \
    ((uint8_t)(((p).data[2] >> 25) & 0xFF))

#define GET_LOC_ID(p) \
    ((uint8_t)(((p).data[3] >> 1) & 0xFF))

#define GET_IS_CORNER(p) \
    ((uint8_t)(((p).data[3] >> 9) & 0x1))

#define GET_NUM_PTS(p) \
    ((uint8_t)(((p).data[3] >> 10) & 0xFF))

#define GET_TAG(p) \
    ((uint8_t)(((p).data[3] >> 24) & 0xFF))

// #define SET_TAG_WAYPOINT(p) \
//     do { \
//         (p).data[3] &= 0x00FFFFFF; \
//         (p).data[3] |= ((uint32_t)TAG_WAYPOINT_IN << 24); \
//     } while(0)



static inline void BuildWaypointStruct(
    SearchSpacePoint_PS *p,
    float x,
    float y,
    uint32_t connectivity,
    uint8_t dim,
    uint8_t loc,
    uint8_t is_corner,
    uint8_t num_pts)
{
    p->data[0] = *(uint32_t*)&x;
    p->data[1] = *(uint32_t*)&y;

    p->data[2] = 0;
    p->data[2] |= (connectivity & 0x01FFFFFF);
    p->data[2] |= ((uint32_t)dim << 25);

    p->data[3] = 0;
    p->data[3] |= ((uint32_t)loc << 1);
    p->data[3] |= ((uint32_t)is_corner << 9);
    p->data[3] |= ((uint32_t)num_pts << 10);

    SET_TAG_WAYPOINT((*p));
}



#endif  //  SEARCH_SPACE_POINT_PS_H