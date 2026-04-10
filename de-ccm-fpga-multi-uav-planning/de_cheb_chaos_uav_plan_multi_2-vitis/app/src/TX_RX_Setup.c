//  TX_RX_Setup.c

#include "TX_RX_Setup.h"
#include "debug_tag.h"

int SendPacket(
    XAxiDma *AxiDmaInstPtr,
    void *tx_buffer,
    u32 packet_length_bytes
)
{
    XAxiDma_BdRing *TxRingPtr;
    XAxiDma_Bd *BdPtr;
    int Status;

    TxRingPtr = XAxiDma_GetTxRing(AxiDmaInstPtr);

    // --------------------------------------------------
    // Allocate exactly ONE BD
    // --------------------------------------------------

    Status = XAxiDma_BdRingAlloc(TxRingPtr, 1, &BdPtr);
    if (Status != XST_SUCCESS) return XST_FAILURE;

    Status = XAxiDma_BdSetBufAddr(
        BdPtr,
        (UINTPTR)tx_buffer
    );
    if (Status != XST_SUCCESS) return XST_FAILURE;

    Status = XAxiDma_BdSetLength(
        BdPtr,
        packet_length_bytes,
        TxRingPtr->MaxTransferLen
    );
    if (Status != XST_SUCCESS) return XST_FAILURE;

    // --------------------------------------------------
    // Mark SOF + EOF on the SAME BD
    // --------------------------------------------------

    XAxiDma_BdSetCtrl(
        BdPtr,
        XAXIDMA_BD_CTRL_TXSOF_MASK |
        XAXIDMA_BD_CTRL_TXEOF_MASK
    );

    XAxiDma_BdSetId(BdPtr, (UINTPTR)tx_buffer);

    Status = XAxiDma_BdRingToHw(
        TxRingPtr,
        1,
        BdPtr
    );

    if (Status != XST_SUCCESS) return XST_FAILURE;

    return XST_SUCCESS;
}


/*****************************************************************************/
/**
*
* This function sets up the TX channel of a DMA engine to be ready for packet
* transmission
*
* @param	AxiDmaInstPtr is the instance pointer to the DMA engine.
*
* @return	XST_SUCCESS if the setup is successful, XST_FAILURE otherwise.
*
* @note		None.
*
******************************************************************************/
int TxSetup(
    XAxiDma *AxiDmaInstPtr,
    UINTPTR bd_space_base,      // Base address of TX BD memory
    UINTPTR bd_space_high,      // High address of TX BD memory
    u32 bd_alignment,           // Usually XAXIDMA_BD_MINIMUM_ALIGNMENT
    int coalesce_count,         // Interrupt coalesce count
    int delay_timer             // Delay timer value
)
{
    XAxiDma_BdRing *TxRingPtr;
    XAxiDma_Bd BdTemplate;
    int Status;
    u32 BdCount;

    //--------------------------------------------------
    // Get TX Ring
    //--------------------------------------------------

    TxRingPtr = XAxiDma_GetTxRing(AxiDmaInstPtr);

    //--------------------------------------------------
    // Disable TX interrupts
    //--------------------------------------------------

    XAxiDma_BdRingIntDisable(
        TxRingPtr,
        XAXIDMA_IRQ_ALL_MASK
    );

    //--------------------------------------------------
    // Set coalescing & delay
    //--------------------------------------------------

    Status = XAxiDma_BdRingSetCoalesce(
        TxRingPtr,
        coalesce_count,
        delay_timer
    );

    if (Status != XST_SUCCESS) {
        xil_printf("TX set coalesce failed %d\r\n", Status);
        return XST_FAILURE;
    }

    //--------------------------------------------------
    // Calculate number of BDs
    //--------------------------------------------------

    BdCount = XAxiDma_BdRingCntCalc(
        bd_alignment,
        bd_space_high - bd_space_base + 1
    );

    //--------------------------------------------------
    // Create BD ring
    //--------------------------------------------------

    Status = XAxiDma_BdRingCreate(
        TxRingPtr,
        bd_space_base,
        bd_space_base,
        bd_alignment,
        BdCount
    );

    if (Status != XST_SUCCESS) {
        xil_printf("TX BD ring create failed %d\r\n", Status);
        return XST_FAILURE;
    }

    //--------------------------------------------------
    // Create clean BD template
    //--------------------------------------------------

    XAxiDma_BdClear(&BdTemplate);

    Status = XAxiDma_BdRingClone(
        TxRingPtr,
        &BdTemplate
    );

    if (Status != XST_SUCCESS) {
        xil_printf("TX BD clone failed %d\r\n", Status);
        return XST_FAILURE;
    }

    //--------------------------------------------------
    // Start TX ring
    //--------------------------------------------------

    Status = XAxiDma_BdRingStart(TxRingPtr);

    if (Status != XST_SUCCESS) {
        xil_printf("TX BD ring start failed %d\r\n", Status);
        return XST_FAILURE;
    }

    return XST_SUCCESS;
}


/*****************************************************************************/
/**
*
* This function sets up RX channel of the DMA engine to be ready for packet
* reception
*
* @param	AxiDmaInstPtr is the pointer to the instance of the DMA engine.
*
* @return	XST_SUCCESS if the setup is successful, XST_FAILURE otherwise.
*
* @note		None.
*
******************************************************************************/
int RxSetup(
    XAxiDma *AxiDmaInstPtr,
    UINTPTR bd_space_base,          // RX BD base address
    UINTPTR bd_space_high,          // RX BD high address
    UINTPTR rx_buffer_base,         // RX data buffer base
    u32 pkt_length_bytes,           // MAX_PKT_LEN equivalent
    u32 bd_alignment,               // Usually XAXIDMA_BD_MINIMUM_ALIGNMENT
    int coalesce_count,             // Interrupt coalesce
    int delay_timer                 // Delay timer
)
{
    XAxiDma_BdRing *RxRingPtr;
    int Status;
    XAxiDma_Bd BdTemplate;
    XAxiDma_Bd *BdPtr;
    XAxiDma_Bd *BdCurPtr;
    u32 BdCount;
    u32 FreeBdCount;
    UINTPTR RxBufferPtr;
    unsigned int Index;

    //--------------------------------------------------
    // Get RX Ring
    //--------------------------------------------------

    RxRingPtr = XAxiDma_GetRxRing(AxiDmaInstPtr);

    //--------------------------------------------------
    // Disable RX interrupts
    //--------------------------------------------------

    XAxiDma_BdRingIntDisable(
        RxRingPtr,
        XAXIDMA_IRQ_ALL_MASK
    );

    //--------------------------------------------------
    // Set coalescing & delay
    //--------------------------------------------------

    Status = XAxiDma_BdRingSetCoalesce(
        RxRingPtr,
        coalesce_count,
        delay_timer
    );

    if (Status != XST_SUCCESS) {
        xil_printf("RX set coalesce failed %d\r\n", Status);
        return XST_FAILURE;
    }

    //--------------------------------------------------
    // Calculate number of BDs
    //--------------------------------------------------

    BdCount = XAxiDma_BdRingCntCalc(
        bd_alignment,
        bd_space_high - bd_space_base + 1
    );

    //--------------------------------------------------
    // Create BD ring
    //--------------------------------------------------

    Status = XAxiDma_BdRingCreate(
        RxRingPtr,
        bd_space_base,
        bd_space_base,
        bd_alignment,
        BdCount
    );

    if (Status != XST_SUCCESS) {
        xil_printf("RX create BD ring failed %d\r\n", Status);
        return XST_FAILURE;
    }

    //--------------------------------------------------
    // Create clean BD template
    //--------------------------------------------------

    XAxiDma_BdClear(&BdTemplate);

    Status = XAxiDma_BdRingClone(
        RxRingPtr,
        &BdTemplate
    );

    if (Status != XST_SUCCESS) {
        xil_printf("RX clone BD failed %d\r\n", Status);
        return XST_FAILURE;
    }

    //--------------------------------------------------
    // Allocate all free BDs
    //--------------------------------------------------

    // FreeBdCount = XAxiDma_BdRingGetFreeCnt(RxRingPtr);

    // Status = XAxiDma_BdRingAlloc(
    //     RxRingPtr,
    //     FreeBdCount,
    //     &BdPtr
    // );

    // We want ONLY ONE RX BD
    // FreeBdCount = 1;
    FreeBdCount = XAxiDma_BdRingGetFreeCnt(RxRingPtr);

    // Status = XAxiDma_BdRingAlloc(
    //     RxRingPtr,
    //     1,
    //     &BdPtr
    // );

    XAxiDma_BdRingAlloc(RxRingPtr, FreeBdCount, &BdPtr);


    if (Status != XST_SUCCESS) {
        xil_printf("RX alloc BD failed %d\r\n", Status);
        return XST_FAILURE;
    }

    //--------------------------------------------------
    // Attach buffers to each BD
    //--------------------------------------------------

    BdCurPtr   = BdPtr;
    RxBufferPtr = rx_buffer_base;

    xil_printf("Requested RX length  = %u, RX MaxTransferLen    = %u\r\n", pkt_length_bytes, RxRingPtr->MaxTransferLen);

    for (Index = 0; Index < FreeBdCount; Index++) {

        Status = XAxiDma_BdSetBufAddr(
            BdCurPtr,
            RxBufferPtr
        );

        if (Status != XST_SUCCESS) {
            xil_printf("RX set buffer addr failed %d\r\n", Status);
            return XST_FAILURE;
        }

        Status = XAxiDma_BdSetLength(
            BdCurPtr,
            pkt_length_bytes,
            RxRingPtr->MaxTransferLen
        );

        if (Status != XST_SUCCESS) {
            xil_printf("RX set length failed %d\r\n", Status);
            return XST_FAILURE;
        }

        XAxiDma_BdSetCtrl(BdCurPtr, 0);
        XAxiDma_BdSetId(BdCurPtr, RxBufferPtr);

        RxBufferPtr += pkt_length_bytes;

        BdCurPtr = (XAxiDma_Bd *)
            XAxiDma_BdRingNext(RxRingPtr, BdCurPtr);
    }

    //--------------------------------------------------
    // Clear receive buffer (optional)
    //--------------------------------------------------

    memset(
        (void *)rx_buffer_base,
        0,
        pkt_length_bytes * FreeBdCount
    );

    //--------------------------------------------------
    // Submit BDs to hardware
    //--------------------------------------------------

    Status = XAxiDma_BdRingToHw(
        RxRingPtr,
        FreeBdCount,
        BdPtr
    );

    if (Status != XST_SUCCESS) {
        xil_printf("RX submit to HW failed %d\r\n", Status);
        return XST_FAILURE;
    }

    //--------------------------------------------------
    // Start RX ring
    //--------------------------------------------------

    Status = XAxiDma_BdRingStart(RxRingPtr);

    if (Status != XST_SUCCESS) {
        xil_printf("RX ring start failed %d\r\n", Status);
        return XST_FAILURE;
    }

    return XST_SUCCESS;
}

