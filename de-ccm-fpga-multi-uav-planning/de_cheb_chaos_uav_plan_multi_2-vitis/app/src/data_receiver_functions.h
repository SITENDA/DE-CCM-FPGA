//  data_receiver_functions.h
#ifndef DATA_RECEIVER_FUNCTIONS_H
#define DATA_RECEIVER_FUNCTIONS_H

#include <xaxidma_bdring.h>
#include <xil_types.h>
#include <xil_printf.h>
#include "debug_tag.h"
#include <stdbool.h>
#include "decoder_funcs.h"
#include <xaxidma.h>
#include <xil_printf.h>
#include "globals.h"


bool process_sent_data(u64 * rx_buffer_base_addr,
                       int RxProcessedBdCount,
                       int max_packet_length,
                       unsigned int num_dimensions, int population_size);
int RefillRxRing(XAxiDma_BdRing *RxRingPtr, UINTPTR BufferBase, UINTPTR BufferHigh, u32 BdBufSize);
void receive_data_from_rx(unsigned int num_dimensions, unsigned int population_size);

#endif  //  DATA_RECEIVER_FUNCTIONS_H