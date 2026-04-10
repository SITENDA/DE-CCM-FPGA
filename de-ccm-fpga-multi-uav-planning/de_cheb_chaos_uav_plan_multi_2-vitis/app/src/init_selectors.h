#ifndef INIT_SELECTORS_H
#define INIT_SELECTORS_H

/* --------------------------------------------------------------------------
 * Init stream selector values
 * Used by PS to tag data and by HLS to route it into internal BRAMs.
 *
 * NOTE:
 *   - Must fit in 3 bits (ap_uint<3>)
 *   - Do NOT reorder once deployed
 * -------------------------------------------------------------------------- */
typedef enum {
    INIT_SEL_COORDS_X   	= 0,  // coords_x[] BRAM
    INIT_SEL_COORDS_Y   	= 1,  // coords_y[] BRAM
    INIT_SEL_CONNECT    	= 2,  // connectivity[] BRAM
    INIT_SEL_META       	= 3,  // meta_data[] BRAM
    INIT_SEL_WP_LOOKUP  	= 4,  // wp_lookup[][] BRAM
	INIT_SEL_CHAOS_SEQ_L  	= 5,  // chaos_seq[] BRAM low bits
	INIT_SEL_CHAOS_SEQ_H  	= 6,  // chaos_seq[] BRAM high bits

} InitSel_t;

#endif /* INIT_SELECTORS_H */
