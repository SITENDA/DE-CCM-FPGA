#ifndef	DE_CHEB_CHAOS_UAV_PLAN_H
#define	DE_CHEB_CHAOS_UAV_PLAN_H

#include <hls_stream.h>
#include <ap_axi_sdata.h>
#include <ap_int.h>
#include <hls_math.h>
#include "uav_debug_types.h"

// --------------------------------------------------------------------------
// AXI Stream typedef (64-bit wide to support double or packed float pairs)
// --------------------------------------------------------------------------
const ap_uint<1> HALF_LO = 0;
const ap_uint<1> HALF_HI = 1;
static const long long COST_SCALE = 100000000000000LL; // 1e14

static const ap_uint<15> GEN_NONE = (ap_uint<15>)32767; // 15 bits all 1s
static const ap_uint<6> RUN_NONE = (ap_uint<6>)63;      // 6 bits all 1s

// --------------------------------------------------------------------------
// Parameter limits — matched with MATLAB setup
// --------------------------------------------------------------------------
#ifdef HLS_CSIM
#define MAX_NDIM 					4
#define MAX_DIMENSIONS 				MAX_NDIM
#define MAX_POINTS_PER_DIM			4
#define MAX_RAW_POINTS				4
#define MAX_POP_SIZE				4
#define MAX_POINTS					MAX_RAW_POINTS
#define MAX_GENERATIONS     		4
#else
#define MAX_NDIM 					128
#define MAX_DIMENSIONS 				MAX_NDIM
#define MAX_GENERATIONS     		1024
#define MAX_POP_SIZE				128
#define	MAX_ROWS					MAX_DIMENSIONS
#define MAX_POINTS_PER_DIM			32
#define MAX_RAW_POINTS				MAX_DIMENSIONS * MAX_POINTS_PER_DIM
#define MAX_POLYGONS        		200
#define MAX_VERTICES_PER_POLYGON   	50
#define MAX_VERTICES        		MAX_POLYGONS * MAX_VERTICES_PER_POLYGON
#define MAX_HOPS					MAX_DIMENSIONS
#define MAX_POINTS					MAX_RAW_POINTS
#define MAX_SEEDS					MAX_POP_SIZE
#define NUM_SEEDS					MAX_SEEDS
#endif

#define VAR_MIN (-100.0f)
#define VAR_MAX (100.0f)

#define BETA_MIN 0.2f
#define BETA_MAX 0.8f
#define PCR 0.2f

#define CHAOS_LENGTH MAX_GENERATIONS
#define CHAOS_INIT 0.75f

#define EUCLIDEAN_DISTANCE_WEIGHT	1.0f
#define CONNECTIVITY_WEIGHT			0.5f
#define SMOOTHNESS_WEIGHT			0.05f


typedef ap_uint<160> 				WaypointConnIndices; //Contains 32 ConnIndices.
typedef ap_uint<5> 					ConnIndex;
typedef ap_uint<6> 					ConnCount;
typedef ap_uint<MAX_POINTS_PER_DIM> ConnMask;

// [7   - 0]   : dimension_id
// [15  - 8]  : num_waypoints (already used in PL)
//typedef ap_uint<16> Dimension;
typedef struct {
    ap_uint<8> id;
    ap_uint<8> count;
} Dimension;


// [15  - 0]   : x_q12_4 (float bits)
// [31  - 16]  : y_q12_4 (float bits)
typedef ap_uint<32> WaypointCoords;
// [39   - 32]   : dimension_id
// [47  - 40]  : num_waypoints (already used in PL)
typedef ap_uint<16> WaypointMeta;

typedef ap_uint<64> ChaosWord;

typedef unsigned int Seed;

// ------------------------------------------------------------
// 16-bit coordinate type (Q12.4 fixed point)
// ------------------------------------------------------------
typedef ap_uint<16> coord16_t;

// 2. SIGNED type for the differences (deltas)
typedef ap_int<17>  delta17_t; // 17 bits to prevent overflow during subtraction

typedef ap_uint<5> LocalId;
typedef ap_uint<8> DimensionId;

typedef LocalId IndividualPath[MAX_DIMENSIONS];

typedef float 				IndividualFitness;

// --------------------------------------------------------------------------
// Utility: float-to-uint32 conversion for AXI stream payloads
// --------------------------------------------------------------------------
inline ap_uint<32> f2u(float val)
{
    union
    {
        float f;
        unsigned int i;
    } bits;
    bits.f = val;
    return bits.i;
}

void de_cheb_chaos_uav_plan(
    // ===============================
    // AXI Stream Output
    // ===============================
    hls::stream<AXI_VAL> &out_stream,
	hls::stream<AXI_VAL_128> &init_stream,

    // ===============================
    // CONTROL / PARAMETERS
    // ===============================
    float start_x_final,
    float start_y_final,
    float target_x_final,
    float target_y_final,

	unsigned int population_size,
	unsigned int num_generations,
    unsigned int num_dimensions,

	unsigned int num_gen_seeds,
	unsigned int num_pop_seeds,

	unsigned int max_waypoints_per_dim,

	coord16_t beta_min,
	coord16_t beta_max,
	coord16_t pCR,

    unsigned int words_per_pkt
);

#endif	//	DE_CHEB_CHAOS_UAV_PLAN_H
