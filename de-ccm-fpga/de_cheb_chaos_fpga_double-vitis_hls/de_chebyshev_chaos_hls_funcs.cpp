
//==========================================================================
//  File: de_chebyshev_chaos_hls_funcs.cpp
//  Description:
//      Functions that are called and used in  the main function of the MpSoC implementation of the Differential Evolution
//      with Chebyshev Chaos based mutation.
//	Purpose:
//      - FPGA-friendly initialization utilities for Differential Evolution
//      - Compatible with de_chebyshev_chaos_1024_5 IP
//      - Uses dimension-specific bounds (lb[d], ub[d])
//==========================================================================

#include "de_chebyshev_chaos_hls_funcs.h"

// --------------------------------------------------------------------------
// Debug Stream Helper (128-bit AXI Stream Version)
// --------------------------------------------------------------------------
void debug_stream_scaled_cost_split(
    hls::stream<AXI_VAL> &out_stream,
    long long scaled_cost,
    DebugTag tag,
    unsigned int gen,
    unsigned int *pkt_counter,
    unsigned int words_per_pkt)
{
#pragma HLS INLINE

    ap_uint<64> full = (ap_uint<64>)scaled_cost;
    ap_uint<32> lo = full.range(31,0);
    ap_uint<32> hi = full.range(63,32);

    // -------------------------------
    // Send LOWER half
    // -------------------------------
    AXI_VAL pkt_lo;
    ap_uint<64> data_lo = 0;

    data_lo.range(31,0)  = lo;
    data_lo.range(39,32) = (ap_uint<8>)tag;
    data_lo.range(55,40) = (ap_uint<16>)gen;
    data_lo.range(56,56) = (ap_uint<1>)0;      // HALF_LO
    data_lo.range(63,57) = 0;

    pkt_lo.data = data_lo;
    pkt_lo.keep = -1;
    pkt_lo.strb = -1;

    unsigned int ctr = *pkt_counter + 1;
    bool last_lo = (ctr >= words_per_pkt);
    pkt_lo.last = last_lo;
    *pkt_counter = last_lo ? 0 : ctr;

    out_stream.write(pkt_lo);

    // -------------------------------
    // Send UPPER half
    // -------------------------------
    AXI_VAL pkt_hi;
    ap_uint<64> data_hi = 0;

    data_hi.range(31,0)  = hi;
    data_hi.range(39,32) = (ap_uint<8>)tag;
    data_hi.range(55,40) = (ap_uint<16>)gen;
    data_hi.range(56,56) = (ap_uint<1>)1;      // HALF_HI
    data_hi.range(63,57) = 0;

    ctr = *pkt_counter + 1;
    bool last_hi = (ctr >= words_per_pkt);
    pkt_hi.last = last_hi;
    *pkt_counter = last_hi ? 0 : ctr;

    pkt_hi.keep = -1;
    pkt_hi.strb = -1;
    pkt_hi.data = data_hi;

    out_stream.write(pkt_hi);
}



// ---------------------------------------------------------------------
// Xorshift32 PRNG: Hardware-stable, uniform [0,1)
// ---------------------------------------------------------------------
float pseudo_random(unsigned int seed, ap_uint<1> load)
{
#pragma HLS INLINE
    static ap_uint<32> x = 123456789;

    if (load == 1)
        x = seed;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;

    const float inv_2pow32 = 1.0 / 4294967296.0f;
    return (float)x * inv_2pow32;
}

double evalfunc(const double parameter[], int dim, CostFunction func_type)
{
#pragma HLS INLINE

    double val = 0.0;

    switch (func_type)
    {
    case FUNC_SPHERE:
        for (int i = 0; i < dim; i++)
#pragma HLS PIPELINE II = 1
            val += parameter[i] * parameter[i];
        break;

    case FUNC_SCHWEFEL_1_2:
        for (int i = 0; i < dim; i++)
        {
            double sum = 0.0;
            for (int j = 0; j <= i; j++)
#pragma HLS PIPELINE II = 1
                sum += parameter[j];
            val += sum * sum;
        }
        break;

    case FUNC_SCHWEFEL_2_21:
    {
        double sum_abs = 0.0;
        double prod_abs = 1.0;
        for (int i = 0; i < dim; i++)
        {
#pragma HLS PIPELINE II = 1
            double t = hls::fabs(parameter[i]);
            sum_abs += t;
            prod_abs *= t;
        }
        val = sum_abs + prod_abs;
        break;
    }

    case FUNC_SCHWEFEL_2_22:
    {
        double sum_abs = 0.0;
        double prod_abs = 1.0;
        for (int i = 0; i < dim; i++)
        {
#pragma HLS PIPELINE II = 1
            double t = hls::fabs(parameter[i]);
            sum_abs += t;
            prod_abs *= t;
        }
        val = sum_abs + prod_abs;
        break;
    }

    case FUNC_ROSENBROCK:
        for (int i = 0; i < dim - 1; i++)
        {
#pragma HLS PIPELINE II = 1
            double t1 = parameter[i + 1] - parameter[i] * parameter[i];
            double t2 = parameter[i] - 1.0;
            val += 100.0 * (t1 * t1) + (t2 * t2);
        }
        break;

    case FUNC_DIXON_PRICE:
    {
        double t1 = parameter[0] - 1.0;
        double t2 = (2.0 * parameter[1] * parameter[1]) - parameter[0];
        val = t1 * t1 + 2.0 * t2 * t2;
        break;
    }

    case FUNC_RASTRIGIN:
    {
        const double A = 10.0;
        const double TWO_PI = 6.283185307179586;
        val = A * dim;

        for (int i = 0; i < dim; i++)
#pragma HLS PIPELINE II = 1
            val += parameter[i] * parameter[i] - A * hls::cos(TWO_PI * parameter[i]);
        break;
    }

    case FUNC_ACKLEY:
    {
        const double TWO_PI = 6.283185307179586;
        double sum_sq = 0.0;
        double sum_cos = 0.0;

        for (int i = 0; i < dim; i++)
        {
#pragma HLS PIPELINE II = 1
            double xi = parameter[i];
            sum_sq += xi * xi;
            sum_cos += hls::cos(TWO_PI * xi);
        }

        double term1 = -20.0 * hls::exp(-0.2 * hls::sqrt(sum_sq / dim));
        double term2 = -hls::exp(sum_cos / dim);
        val = term1 + term2 + 20.0 + 2.718281828459045;
        break;
    }

    default:
        // fallback: Dixon–Price
        val = (parameter[0] - 1.0) * (parameter[0] - 1.0);
        break;
    }

    return val;
}




// --------------------------------------------------------------------------
// FPGA-friendly Random Integer Generator (for index selection)
// --------------------------------------------------------------------------
unsigned int random_inter(unsigned int seed, ap_uint<1> load)
{
#pragma HLS INLINE
    static ap_uint<32> lfsr1;
    if (load == 1)
        lfsr1 = seed;

    bool b_32 = lfsr1.get_bit(31);
    bool b_22 = lfsr1.get_bit(21);
    bool b_2 = lfsr1.get_bit(1);
    bool b_1 = lfsr1.get_bit(0);
    bool new_bit = b_32 ^ b_22 ^ b_2 ^ b_1;

    lfsr1 = lfsr1 >> 1;
    lfsr1.set_bit(31, new_bit);

    return lfsr1.to_uint();
}

// --------------------------------------------------------------------------
// Create Random Integer Sequence [0, population_size - 1] (Fisher-Yates shuffle)
// --------------------------------------------------------------------------
void Rand_Seq_Integer(unsigned int Rand_Seq[MAX_NPOP], unsigned int population_size)
{
#pragma HLS INLINE off
    for (int i = population_size - 1; i > 1; i--)
    {
#pragma HLS PIPELINE II = 1
        unsigned int a = i;
        unsigned int b = random_inter() % (i - 1);
        unsigned int tmp = Rand_Seq[a];
        Rand_Seq[a] = Rand_Seq[b];
        Rand_Seq[b] = tmp;
    }

    // Swap the first two to improve randomness
    unsigned int t = Rand_Seq[0];
    Rand_Seq[0] = Rand_Seq[1];
    Rand_Seq[1] = t;
}

// --------------------------------------------------------------------------
// Population Initialization (Dimension-specific bounds)
// --------------------------------------------------------------------------
//
// X : population matrix [population_size × num_dimensions]
// val : fitness values per individual
// gbest_val : best cost found
// gbest : best vector
// lb, ub : lower/upper bound arrays [num_dimensions]
// func_type : evaluation function selector
// seed : RNG seed
// --------------------------------------------------------------------------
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
    unsigned int seed)
{
#pragma HLS INLINE off

    // Initialize random seed
    (void)pseudo_random(seed, 1);
    (void)random_inter(seed, 1);

// ----------------------------------------------------------
// 1️⃣ Initialize each individual in the population
// ----------------------------------------------------------
init_pop_loop:
    for (int i = 0; i < population_size; i++)
    {
#pragma HLS LOOP_TRIPCOUNT max = MAX_NPOP
        for (int j = 0; j < num_dimensions; j++)
        {
#pragma HLS PIPELINE II = 1
            float r = pseudo_random(); // Uniform [0,1)
            float range = ub[j] - lb[j];
            X[i][j] = lb[j] + range * r;
        }
    }

    // ----------------------------------------------------------
    // 2️⃣ Evaluate each individual's cost
    // ----------------------------------------------------------
    gbest_val = 1e9f;
    int best_index = 0;

eval_loop:
    for (int i = 0; i < population_size; i++)
    {
#pragma HLS LOOP_TRIPCOUNT max = MAX_NPOP
        val[i] = evalfunc(X[i], num_dimensions, func_type);
        if (val[i] < gbest_val)
        {
            gbest_val = val[i];
            best_index = i;
        }
    }

    // ----------------------------------------------------------
    // 3️⃣ Store best vector
    // ----------------------------------------------------------
    for (int d = 0; d < num_dimensions; d++)
    {
#pragma HLS PIPELINE II = 1
        gbest[d] = X[best_index][d];
    }
}


long long scale_cost(float cost) {
    float scaled = cost * (float)COST_SCALE;     // stays float
    long long out = (long long)scaled;           // convert at end
    return out;
}

void debug_stream_float_packet(
    hls::stream<AXI_VAL> &out_stream,
    float value,
    DebugTag tag,
    unsigned int gen,
    unsigned int *pkt_counter,
    unsigned int words_per_pkt)
{
#pragma HLS INLINE

    AXI_VAL pkt;
    ap_uint<64> word = 0;

    // Pack the float value
    ap_uint<32> fbits = *((ap_uint<32>*)&value);
    word.range(31,0) = fbits;

    // Tag
    word.range(39,32) = (ap_uint<8>)tag;

    // Gen (fits in 16 bits)
    word.range(55,40) = (ap_uint<16>)gen;

    // half_flag = 0 → meaning "full float"
    word.range(56,56) = (ap_uint<1>)0;

    // Reserved
    word.range(63,57) = 0;

    // TLAST logic
    unsigned int ctr = *pkt_counter + 1;
    bool is_last = (ctr >= words_per_pkt);

    pkt.data = word;
    pkt.keep = -1;
    pkt.strb = -1;
    pkt.last = is_last;
    *pkt_counter = is_last ? 0 : ctr;

    out_stream.write(pkt);
}


