//==========================================================================
//  File: de_cheb_chaos_fpga.h
//  Description:
//      Differential Evolution with Chebyshev Chaotic Sequence
//      (FPGA version, BRAM-based chaos source)
//      Parameters tuned to match MATLAB implementation limits
//==========================================================================

#ifndef DE_CHEB_CHAOS_FPGA_H
#define DE_CHEB_CHAOS_FPGA_H

#include <hls_stream.h>
#include <ap_axi_sdata.h>
#include <ap_int.h>
#include <hls_math.h>

// --------------------------------------------------------------------------
// AXI Stream typedef (64-bit wide to support double or packed float pairs)
// --------------------------------------------------------------------------
typedef ap_axiu<64, 0, 0, 0> AXI_VAL;
const ap_uint<1> HALF_LO = 0;
const ap_uint<1> HALF_HI = 1;
static const long long COST_SCALE = 100000000000000LL; // 1e14

// --------------------------------------------------------------------------
// Parameter limits — matched with MATLAB setup
// --------------------------------------------------------------------------
#ifdef HLS_CSIM
#define MAX_NDIM 8
#define MAX_NPOP 8
#define MAX_GEN 16
#define MAX_RUNS_PER_FUNC 3
#else
#define MAX_NDIM 30
#define MAX_NPOP 100
#define MAX_GEN 1024
#define MAX_RUNS_PER_FUNC 20
#endif

#define VAR_MIN (-100.0f)
#define VAR_MAX (100.0f)

#define BETA_MIN 0.2f
#define BETA_MAX 0.8f
#define PCR 0.2f

#define CHAOS_LENGTH MAX_GEN
#define CHAOS_INIT 0.75f

static const ap_uint<15> GEN_NONE = (ap_uint<15>)32767; // 15 bits all 1s
static const ap_uint<6> RUN_NONE = (ap_uint<6>)63;      // 6 bits all 1s

// -----------------------------------------------------------------------------
// Expanded DebugTag Enumeration (Function-Specific Debugging)
// -----------------------------------------------------------------------------
//
// These tags help identify what kind of value is being streamed to the host
// (mutation, chaos, costs, etc.), and — crucially — which cost function it
// corresponds to when running multiple test functions (Sphere, Rosenbrock, etc.)
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// DebugTag enumeration (expanded)
// -----------------------------------------------------------------------------
enum DebugTag : unsigned int
{
    TAG_BEST_COST_SPHERE,
    TAG_BEST_COST_SCHWEFEL_1_2,
    TAG_BEST_COST_SCHWEFEL_2_21,
    TAG_BEST_COST_SCHWEFEL_2_22,
    TAG_BEST_COST_ROSENBROCK,
    TAG_BEST_COST_DIXON_PRICE,
    TAG_BEST_COST_RASTRIGIN,
    TAG_BEST_COST_ACKLEY,

    TAG_BEST_VECTOR_SPHERE,
    TAG_BEST_VECTOR_SCHWEFEL_1_2,
    TAG_BEST_VECTOR_SCHWEFEL_2_21,
    TAG_BEST_VECTOR_SCHWEFEL_2_22,
    TAG_BEST_VECTOR_ROSENBROCK,
    TAG_BEST_VECTOR_DIXON_PRICE,
    TAG_BEST_VECTOR_RASTRIGIN,
    TAG_BEST_VECTOR_ACKLEY,

    TAG_FINAL_COST_SPHERE,
    TAG_FINAL_COST_SCHWEFEL_1_2,
    TAG_FINAL_COST_SCHWEFEL_2_21,
    TAG_FINAL_COST_SCHWEFEL_2_22,
    TAG_FINAL_COST_ROSENBROCK,
    TAG_FINAL_COST_DIXON_PRICE,
    TAG_FINAL_COST_RASTRIGIN,
    TAG_FINAL_COST_ACKLEY,

	TAG_PADDING,
	TAG_INIT_POP,
    TAG_UNKNOWN
};

// -----------------------------------------------------------------------------
// Benchmark Function Type Enumeration
// -----------------------------------------------------------------------------
enum CostFunction
{
    FUNC_SPHERE = 1,
    FUNC_SCHWEFEL_1_2,
    FUNC_SCHWEFEL_2_21,
    FUNC_SCHWEFEL_2_22,
    FUNC_ROSENBROCK,
    FUNC_DIXON_PRICE,
    FUNC_RASTRIGIN,
    FUNC_ACKLEY
};

// List of benchmark functions to test
const CostFunction func_list[] = {
    FUNC_SPHERE,
    FUNC_SCHWEFEL_1_2,
    FUNC_SCHWEFEL_2_21,
    FUNC_SCHWEFEL_2_22,
    FUNC_ROSENBROCK,
    FUNC_DIXON_PRICE,
    FUNC_RASTRIGIN,
    FUNC_ACKLEY
};

const int NUM_FUNCS = sizeof(func_list) / sizeof(func_list[0]);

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

// -----------------------------------------------------------------------------
// Helper: Get the appropriate BEST VECTOR tag based on function type
// -----------------------------------------------------------------------------
inline DebugTag get_best_cost_tag(CostFunction func)
{
    switch (func)
    {
    case FUNC_SPHERE:
        return TAG_BEST_COST_SPHERE;
    case FUNC_SCHWEFEL_1_2:
        return TAG_BEST_COST_SCHWEFEL_1_2;
    case FUNC_SCHWEFEL_2_21:
        return TAG_BEST_COST_SCHWEFEL_2_21;
    case FUNC_SCHWEFEL_2_22:
        return TAG_BEST_COST_SCHWEFEL_2_22;
    case FUNC_ROSENBROCK:
        return TAG_BEST_COST_ROSENBROCK;
    case FUNC_DIXON_PRICE:
        return TAG_BEST_COST_DIXON_PRICE;
    case FUNC_RASTRIGIN:
        return TAG_BEST_COST_RASTRIGIN;
    case FUNC_ACKLEY:
        return TAG_BEST_COST_ACKLEY;
    default:
        return TAG_UNKNOWN;
    }
}

inline DebugTag get_best_vector_tag(CostFunction func)
{
    switch (func)
    {
    case FUNC_SPHERE:
        return TAG_BEST_VECTOR_SPHERE;
    case FUNC_SCHWEFEL_1_2:
        return TAG_BEST_VECTOR_SCHWEFEL_1_2;
    case FUNC_SCHWEFEL_2_21:
        return TAG_BEST_VECTOR_SCHWEFEL_2_21;
    case FUNC_SCHWEFEL_2_22:
        return TAG_BEST_VECTOR_SCHWEFEL_2_22;
    case FUNC_ROSENBROCK:
        return TAG_BEST_VECTOR_ROSENBROCK;
    case FUNC_DIXON_PRICE:
        return TAG_BEST_VECTOR_DIXON_PRICE;
    case FUNC_RASTRIGIN:
        return TAG_BEST_VECTOR_RASTRIGIN;
    case FUNC_ACKLEY:
        return TAG_BEST_VECTOR_ACKLEY;
    default:
        return TAG_UNKNOWN;
    }
}

inline DebugTag get_final_cost_tag(CostFunction func)
{
    switch (func)
    {
    case FUNC_SPHERE:
        return TAG_FINAL_COST_SPHERE;
    case FUNC_SCHWEFEL_1_2:
        return TAG_FINAL_COST_SCHWEFEL_1_2;
    case FUNC_SCHWEFEL_2_21:
        return TAG_FINAL_COST_SCHWEFEL_2_21;
    case FUNC_SCHWEFEL_2_22:
        return TAG_FINAL_COST_SCHWEFEL_2_22;
    case FUNC_ROSENBROCK:
        return TAG_FINAL_COST_ROSENBROCK;
    case FUNC_DIXON_PRICE:
        return TAG_FINAL_COST_DIXON_PRICE;
    case FUNC_RASTRIGIN:
        return TAG_FINAL_COST_RASTRIGIN;
    case FUNC_ACKLEY:
        return TAG_FINAL_COST_ACKLEY;
    default:
        return TAG_UNKNOWN;
    }
}

// --------------------------------------------------------------------------
// Top-level HLS function prototype
// --------------------------------------------------------------------------
// This kernel implements DE + Chebyshev chaotic driver
// The chaotic sequence is small (1024 doubles = 8 KB),
// so it is read from on-chip BRAM instead of DDR.
void de_cheb_chaos_fpga(
    hls::stream<AXI_VAL> &out_stream,

    // Population buffers in BRAM (each up to 40 × 30 = 1200 floats)
    volatile float parent_pop[MAX_NPOP * MAX_NDIM],
    volatile float mutant_pop[MAX_NPOP * MAX_NDIM],
    volatile float trial_pop[MAX_NPOP * MAX_NDIM],

    // Cost vectors
    volatile float parent_cost[MAX_NPOP],
    volatile float trial_cost[MAX_NPOP],

    // Bounds per dimension (30 floats each)
    volatile float lb[MAX_NDIM],
    volatile float ub[MAX_NDIM],

    // Chaotic sequence buffer (BRAM-resident)
    volatile double chaos_seq[CHAOS_LENGTH],

    // Scalar parameters
    unsigned int num_dimensions,  // D = 30
    unsigned int population_size, // nPop = 40
    unsigned int max_generations, // 1024
    unsigned int words_per_pkt, // for AXI debug streaming
	unsigned int run_seed,
	unsigned int func_id,
    float beta_min,             // 0.2f
    float beta_max,             // 0.8f
    float pCR                   // 0.2f
);

#endif // DE_CHEB_CHAOS_FPGA_H
