#include "xde_cheb_chaos_fpga.h"

XDe_cheb_chaos_fpga_Config XDe_cheb_chaos_fpga_ConfigTable[] __attribute__ ((section (".drvcfg_sec"))) = {

	{
		"xlnx,de-cheb-chaos-fpga-1.0", /* compatible */
		0x80010000 /* reg */
	},
	 {
		 NULL
	}
};