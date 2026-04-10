//  TX_RX_Setup.h
#ifndef TX_RX_SETUP_H
#define TX_RX_SETUP_H

#include <xaxidma.h>
#include <sleep.h>
#include <xaxidma.h>
#include <xaxidma_bdring.h>

int SendPacket(
    XAxiDma *AxiDmaInstPtr,
    void *tx_buffer,
    u32 packet_length_bytes
);

int TxSetup(
    XAxiDma *AxiDmaInstPtr,
    UINTPTR bd_space_base,      // Base address of TX BD memory
    UINTPTR bd_space_high,      // High address of TX BD memory
    u32 bd_alignment,           // Usually XAXIDMA_BD_MINIMUM_ALIGNMENT
    int coalesce_count,         // Interrupt coalesce count
    int delay_timer             // Delay timer value
);

int RxSetup(
    XAxiDma *AxiDmaInstPtr,
    UINTPTR bd_space_base,          // RX BD base address
    UINTPTR bd_space_high,          // RX BD high address
    UINTPTR rx_buffer_base,         // RX data buffer base
    u32 pkt_length_bytes,           // MAX_PKT_LEN equivalent
    u32 bd_alignment,               // Usually XAXIDMA_BD_MINIMUM_ALIGNMENT
    int coalesce_count,             // Interrupt coalesce
    int delay_timer                 // Delay timer
);


#endif  //  TX_RX_SETUP_H