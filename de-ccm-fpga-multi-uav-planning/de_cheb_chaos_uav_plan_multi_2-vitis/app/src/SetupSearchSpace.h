#ifndef SETUP_SEARCH_SPACE_H
#define SETUP_SEARCH_SPACE_H

#include "main.h"
#include "globals.h"
#include "bin_file_to_ddr.h"
#include <xil_printf.h>

int setup_search_space(
    unsigned int* num_obstacles,
    unsigned int* num_vertices,
    unsigned int* num_dimensions
);

#endif  //    SETUP_SEARCH_SPACE_H