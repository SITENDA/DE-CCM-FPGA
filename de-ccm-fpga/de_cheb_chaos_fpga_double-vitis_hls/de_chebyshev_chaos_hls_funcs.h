//==========================================================================
//  File: de_chebyshev_chaos_hls_funcs.h
//  Description:
//      Prototypes for functions that are called and used in  the main function of the MpSoC implementation of the Differential Evolution
//      with Chebyshev Chaos based mutation.
//==========================================================================

#ifndef DE_CHEBYSHEV_CHAOS_HLS_FUNCS_H
#define DE_CHEBYSHEV_CHAOS_HLS_FUNCS_H

#include "de_cheb_chaos_fpga.h"

// --------------------------------------------------------------------------
// Optional debug streamer (HLS-friendly)
// --------------------------------------------------------------------------

void debug_stream_scaled_cost_split(
    hls::stream<AXI_VAL> &out_stream,
    long long scaled_cost,
    DebugTag tag,
    unsigned int gen,
    unsigned int *pkt_counter,
    unsigned int words_per_pkt);
void debug_stream_float_packet(
    hls::stream<AXI_VAL> &out_stream,
    float value,
    DebugTag tag,
    unsigned int gen,
    unsigned int *pkt_counter,
    unsigned int words_per_pkt);

void initialize_population(
    float X[MAX_NPOP][MAX_NDIM],
    float val[MAX_NPOP],
    float &gbest_val,
    float gbest[MAX_NDIM],
    const float lb[MAX_NDIM],
    const float ub[MAX_NDIM],
    int num_dimensions,
    int population_size,
    CostFunction func_type,
    unsigned int seed);
void Rand_Seq_Integer(unsigned int Rand_Seq[MAX_NPOP], unsigned int population_size);
float pseudo_random(unsigned int seed = 65534, ap_uint<1> load = 0);
unsigned int random_inter(unsigned int seed = 65534, ap_uint<1> load = 0);
long long scale_cost(float cost) ;

// --------------------------------------------------------------------------
// Chaos-based pseudo-random generator
// --------------------------------------------------------------------------
inline float chaos_rand(float x, float salt)
{
#pragma HLS INLINE
    float v = hls::fabsf(hls::sin(x * 12.9898f + salt * 78.233f) * 43758.5453f);
    return v - (int)v;
}

// -----------------------------------------------------------------------------
// Function-specific bounds (PL-side hardcoded, now includes Rastrigin + Ackley)
// -----------------------------------------------------------------------------
inline void get_function_bounds(CostFunction f, float lb[MAX_NDIM], float ub[MAX_NDIM], int dim)
{
#pragma HLS INLINE
    float lower, upper;

    switch (f)
    {
    case FUNC_SPHERE:
        lower = -5.12f;
        upper = 5.12f;
        break;

    case FUNC_SCHWEFEL_1_2:
        lower = -100.0f;
        upper = 100.0f;
        break;

    case FUNC_SCHWEFEL_2_21:
        lower = -10.0f;
        upper = 10.0f;
        break;

    case FUNC_SCHWEFEL_2_22:
        lower = -10.0f;
        upper = 10.0f;
        break;

    case FUNC_ROSENBROCK:
        lower = -2.048f;
        upper = 2.048f;
        break;

    case FUNC_DIXON_PRICE:
        lower = -10.0f;
        upper = 10.0f;
        break;

    // -------------------------------------------------------
    // NEW: RASTRIGIN
    // Standard domain: [-5.12 , 5.12]
    // -------------------------------------------------------
    case FUNC_RASTRIGIN:
        lower = -5.12f;
        upper = 5.12f;
        break;

    // -------------------------------------------------------
    // NEW: ACKLEY
    // Standard domain: [-32.768 , 32.768]
    // -------------------------------------------------------
    case FUNC_ACKLEY:
        lower = -32.768f;
        upper = 32.768f;
        break;

    // -------------------------------------------------------
    // DEFAULT (fallback)
    // -------------------------------------------------------
    default:
        lower = -10.0f;
        upper = 10.0f;
        break;
    }

set_bounds_loop:
    for (int i = 0; i < dim; i++)
    {
#pragma HLS PIPELINE II = 1
        lb[i] = lower;
        ub[i] = upper;
    }
}

// --------------------------------------------------------------------------
// General Evaluation Function (multi-function benchmark)
// --------------------------------------------------------------------------
inline float evalfunc(const float parameter[], int dim, CostFunction func_type)
{
#pragma HLS INLINE

    float val = 0.0f;

    switch (func_type)
    {

    // -------------------------------------------------------
    // 1. SPHERE
    // -------------------------------------------------------
    case FUNC_SPHERE:
    {
    func_sphere:
        for (int i = 0; i < dim; i++)
        {
#pragma HLS PIPELINE II = 1
            val += parameter[i] * parameter[i];
        }
        break;
    }

    // -------------------------------------------------------
    // 2. SCHWEFEL 1.2
    // -------------------------------------------------------
    case FUNC_SCHWEFEL_1_2:
    {
    func_sch12:
        for (int i = 0; i < dim; i++)
        {
            float val2 = 0.0f;
        func_sch12_inner:
            for (int j = 0; j <= i; j++)
            {
#pragma HLS PIPELINE II = 1
                val2 += parameter[j];
            }
            val += val2 * val2;
        }
        break;
    }

    // -------------------------------------------------------
    // 3. SCHWEFEL 2.21
    // -------------------------------------------------------
    case FUNC_SCHWEFEL_2_21:
    {
        float tmp = 1.0f, tmp2;
    func_sch221:
        for (int i = 0; i < dim; i++)
        {
#pragma HLS PIPELINE II = 1
            tmp2 = hls::fabsf(parameter[i]);
            val += tmp2;
            tmp *= tmp2;
        }
        val += tmp;
        break;
    }

    // -------------------------------------------------------
    // 4. SCHWEFEL 2.22
    // -------------------------------------------------------
    case FUNC_SCHWEFEL_2_22:
    {
        float sum_abs = 0.0f;
        float prod_abs = 1.0f;

    func_sch222:
        for (int i = 0; i < dim; i++)
        {
#pragma HLS PIPELINE II = 1
            float xi_abs = hls::fabsf(parameter[i]);
            sum_abs += xi_abs;
            prod_abs *= xi_abs;
        }

        val = sum_abs + prod_abs;
        break;
    }

    // -------------------------------------------------------
    // 5. ROSENBROCK
    // -------------------------------------------------------
    case FUNC_ROSENBROCK:
    {
    func_rosen:
        for (int i = 0; i < dim - 1; i++)
        {
#pragma HLS PIPELINE II = 1
            float t1 = parameter[i + 1] - parameter[i] * parameter[i];
            float t2 = parameter[i] - 1.0f;
            val += 100.0f * (t1 * t1) + (t2 * t2);
        }
        break;
    }

    // -------------------------------------------------------
    // 6. DIXON–PRICE
    // -------------------------------------------------------
    case FUNC_DIXON_PRICE:
    {
        float tmp1 = (parameter[0] - 1.0f) * (parameter[0] - 1.0f);
        float tmp2 = (2.0f * parameter[1] * parameter[1]) - parameter[0];
        val = tmp1 * tmp1 + 2.0f * tmp2 * tmp2;
        break;
    }

    // -------------------------------------------------------
    // 7. RASTRIGIN (NEW)
    // f(x) = A*n + Σ[(x_i)^2 – A cos(2πxi)]
    // A = 10
    // -------------------------------------------------------
    case FUNC_RASTRIGIN:
    {
        const float A = 10.0f;
        const float TWO_PI = 6.283185307179586f;

        val = A * dim;

    func_rastr:
        for (int i = 0; i < dim; i++)
        {
#pragma HLS PIPELINE II = 1
            float xi = parameter[i];
            val += (xi * xi) - (A * hls::cosf(TWO_PI * xi));
        }
        break;
    }

    // -------------------------------------------------------
    // 8. ACKLEY (NEW)
    //
    // f(x) = -20 * exp(-0.2 * sqrt(1/n Σ xi^2))
    //        - exp(1/n Σ cos(2πxi))
    //        + 20 + e
    // -------------------------------------------------------
    case FUNC_ACKLEY:
    {
        const float TWO_PI = 6.283185307179586f;
        const float inv_dim = 1.0f / (float)dim;

        float sum_sq = 0.0f;
        float sum_cos = 0.0f;

    func_ackley:
        for (int i = 0; i < dim; i++)
        {
#pragma HLS PIPELINE II = 1
            float xi = parameter[i];
            sum_sq += xi * xi;
            sum_cos += hls::cosf(TWO_PI * xi);
        }

        float term1 = -20.0f * hls::expf(-0.2f * hls::sqrtf(sum_sq * inv_dim));
        float term2 = -hls::expf(sum_cos * inv_dim);

        val = term1 + term2 + 20.0f + 2.7182818f;
        break;
    }

    // -------------------------------------------------------
    // DEFAULT → fallback to DIXON-PRICE
    // -------------------------------------------------------
    default:
    {
        float tmp1 = (parameter[0] - 1.0f) * (parameter[0] - 1.0f);
        float tmp2 = (2.0f * parameter[1] * parameter[1]) - parameter[0];
        val = tmp1 * tmp1 + 2.0f * tmp2 * tmp2;
        break;
    }
    }

    return val;
}

#endif //	DE_CHEBYSHEV_CHAOS_HLS_FUNCS_H
