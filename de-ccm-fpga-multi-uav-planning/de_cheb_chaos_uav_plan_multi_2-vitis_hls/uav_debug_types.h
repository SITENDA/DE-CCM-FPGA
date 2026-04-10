#ifndef UAV_DEBUG_TYPES_H
#define UAV_DEBUG_TYPES_H

#include <hls_stream.h>
#include <ap_axi_sdata.h>
#include <ap_int.h>

// 64-bit AXI debug stream word
typedef ap_axiu<64, 0, 0, 0> AXI_VAL;
typedef ap_axiu<128, 0, 0, 0> AXI_VAL_128;

#endif
