#include "initial_dma_setup.h"


int initial_dma_setup(int* Status, XAxiDma* AxiDma)
{
    #ifdef __aarch64__
    Xil_SetTlbAttributes(DIMENSION_POINTS_DDR_BASE, MARK_UNCACHEABLE);
    #endif

	XAxiDma_Config *Config;

    #if defined(XPAR_UARTNS550_0_BASEADDR)

        Uart550_Setup();

    #endif

    #ifdef __aarch64__
        Xil_SetTlbAttributes(TX_BD_SPACE_BASE, MARK_UNCACHEABLE);
        Xil_SetTlbAttributes(RX_BD_SPACE_BASE, MARK_UNCACHEABLE);
    #endif

    #ifndef SDT
        Config = XAxiDma_LookupConfig(DMA_DEV_ID);
        if (!Config) {
            xil_printf("No config found for %d\r\n", DMA_DEV_ID);

            return XST_FAILURE;
        }
    #else
        Config = XAxiDma_LookupConfig(XPAR_XAXIDMA_0_BASEADDR);
        if (!Config) {
            xil_printf("No config found for %d\r\n", XPAR_XAXIDMA_0_BASEADDR);

            return XST_FAILURE;
        }
    #endif

	/* Initialize DMA engine */
	*Status = XAxiDma_CfgInitialize(AxiDma, Config);
	if (Status != XST_SUCCESS) {
		xil_printf("Initialization failed %d\r\n", Status);
		return XST_FAILURE;
	}

	if (!XAxiDma_HasSg(AxiDma)) {
		xil_printf("Device configured as Simple mode \r\n");

		return XST_FAILURE;
	}
}