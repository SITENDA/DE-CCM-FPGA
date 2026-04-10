set(UARTLITE_NUM_DRIVER_INSTANCES "")
set(UARTNS550_NUM_DRIVER_INSTANCES "")
set(UARTPS_NUM_DRIVER_INSTANCES "psu_uart_0")
set(UARTPS0_PROP_LIST "0xff000000")
list(APPEND TOTAL_UARTPS_PROP_LIST UARTPS0_PROP_LIST)
set(UARTPSV_NUM_DRIVER_INSTANCES "")
set(DDR psu_ddr_0)
set(psu_ddr_1 "0x800000000;0x80000000")
set(psu_ddr_0 "0x0;0x7ff00000")
set(psu_ocm_0 "0xfffc0000;0x40000")
set(axi_bram_2 "0xa0020000;0x20000")
set(axi_bram_4 "0xa0000000;0x20000")
set(axi_bram_6 "0xa0040000;0x20000")
set(axi_bram_0 "0xa0060000;0x2000")
set(axi_bram_1 "0xa0064000;0x2000")
set(axi_bram_3 "0xa0062000;0x2000")
set(axi_bram_5 "0xa0066000;0x2000")
set(axi_bram_7 "0xa0068000;0x2000")
set(TOTAL_MEM_CONTROLLERS "psu_ddr_1;psu_ddr_0;psu_ocm_0;axi_bram_2;axi_bram_4;axi_bram_6;axi_bram_0;axi_bram_1;axi_bram_3;axi_bram_5;axi_bram_7")
set(MEMORY_SECTION "MEMORY
{
	psu_ddr_1 : ORIGIN = 0x800000000, LENGTH = 0x80000000
	psu_ddr_0 : ORIGIN = 0x0, LENGTH = 0x7ff00000
	psu_qspi_linear_0 : ORIGIN = 0xc0000000, LENGTH = 0x20000000
	psu_ocm_0 : ORIGIN = 0xfffc0000, LENGTH = 0x40000
	axi_bram_2 : ORIGIN = 0xa0020000, LENGTH = 0x20000
	axi_bram_4 : ORIGIN = 0xa0000000, LENGTH = 0x20000
	axi_bram_6 : ORIGIN = 0xa0040000, LENGTH = 0x20000
	axi_bram_0 : ORIGIN = 0xa0060000, LENGTH = 0x2000
	axi_bram_1 : ORIGIN = 0xa0064000, LENGTH = 0x2000
	axi_bram_3 : ORIGIN = 0xa0062000, LENGTH = 0x2000
	axi_bram_5 : ORIGIN = 0xa0066000, LENGTH = 0x2000
	axi_bram_7 : ORIGIN = 0xa0068000, LENGTH = 0x2000
}")
set(STACK_SIZE 0x2000)
set(HEAP_SIZE 0x2000)
