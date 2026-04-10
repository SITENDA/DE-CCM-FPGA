#ifndef CONFIGURE_DE_CHEB_CHAOS_H
#define CONFIGURE_DE_CHEB_CHAOS_H

#include <xil_types.h>
#include <xil_io.h>
#include <xaxidma.h>
#include "xaxidma.h"

#include "main.h"
#include "printers.h"
#include "uav_de_ip_regs.h"

void configure_de_cheb_chaos(
    double start_x,
    double start_y,
    double target_x,
    double target_y,

    int num_dimensions,
    uint32_t total_init_words,

    double T0_equivalent,

    XAxiDma* AxiDma
    );

#endif  //  CONFIGURE_DE_CHEB_CHAOS_H