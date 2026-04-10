//  packet_definitions.h
#ifndef PACKET_DEFINITIONS_H
#define PACKET_DEFINITIONS_H

#include <stdbool.h>
#include <xil_types.h>


typedef struct {
    u64     raw;
    u8      individual_id;   // bits 2:0
    u8      retry_id;        // bits 8:3
    u16     hop_id;          // bits 17:9
    u16     current_wp_idx;  // bits 31:18
    u8      loc_id;          // bits 38:32
    u8      current_dim_id;  // bits 43:39
    u8      target_dim_id;   // bits 48:44
    bool    path_complete;   // bit 49
    bool    is_term;         // bit 50
    u8      neighbor_count;  // bits 55:51
} DebugGenIndividualPacket;

typedef struct {
    u64     raw;     // full raw 64-bit packet
    u8      individual_id;
    u16     hop_id;
    u8      local_id;
    u8      dimension_id;
    bool    is_terminal;     // 8-bit tag
} PopInfoPacket;

typedef struct {
    uint64_t raw;
    uint32_t connectivity; // 25 bits
    uint8_t  dimension_id; // 8 bits
    uint8_t  local_id;     // 8 bits
    uint16_t hop_id;       // 9 bits
} ConnDimLocPacket;

typedef struct {
    u64      raw;
    u32      total_weight;         // bits 20:0
    u32      random_val;           // bits 41:21
    u8       selected_neighbor_idx; // bits 46:42
    u16      hop_id;               // bits 55:47
} DebugWeightedResultPacket;

typedef struct {
    u64     raw;
    u8      target_local_id; // bits 7:0
    u8      target_dim_id;   // bits 15:8
    u8      dx;              // bits 19:16
    u8      dy_offset;       // bits 23:20 (dy + 2)
    u16     hop_id;          // bits 32:24
} DebugNeighborFoundPacket;

// Struct for the packet that holds one single float
typedef struct DebugSingleFloatPacket
{
    u64     raw;
    u8      tag;
    u32     u32_value;
    float   fvalue;
} DebugSingleFloatPacket;

#endif  //  PACKET_DEFINITIONS_H