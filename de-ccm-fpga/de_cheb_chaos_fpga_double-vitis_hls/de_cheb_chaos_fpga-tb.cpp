//==========================================================================
//  File: de_cheb_chaos_fpga-tb.cpp
//  Description:
//      CPU–FPGA split testbench for DE + Chebyshev Chaos IP
//      (multi-function testing: sends CostFunction to DUT)
//==========================================================================

#include <iostream>
#include <iomanip>
#include <string>
#include <algorithm>
#include <cmath>
#include "de_cheb_chaos_fpga.h"
#include "de_chebyshev_chaos_hls_funcs.h"
#include <cstdlib>
#include <ctime>


using namespace std;

// --------------------------------------------------------------------------
// Convert DebugTag to human-readable string
// --------------------------------------------------------------------------
const char *tag_to_string(uint8_t tag)
{
    switch (tag)
    {
    // ---------------- Best Cost ----------------
    case TAG_BEST_COST_SPHERE:
        return "BEST_COST_SPHERE";
    case TAG_BEST_COST_SCHWEFEL_1_2:
        return "BEST_COST_SCH12";
    case TAG_BEST_COST_SCHWEFEL_2_21:
        return "BEST_COST_SCH221";
    case TAG_BEST_COST_SCHWEFEL_2_22:
        return "BEST_COST_SCH222";
    case TAG_BEST_COST_ROSENBROCK:
        return "BEST_COST_ROSENBROCK";
    case TAG_BEST_COST_DIXON_PRICE:
        return "BEST_COST_DIXON";
    case TAG_BEST_COST_RASTRIGIN:
        return "BEST_COST_RASTRIGIN";
    case TAG_BEST_COST_ACKLEY:
        return "BEST_COST_ACKLEY";

    // ---------------- Best Vector ----------------
    case TAG_BEST_VECTOR_SPHERE:
        return "BEST_VECTOR_SPHERE";
    case TAG_BEST_VECTOR_SCHWEFEL_1_2:
        return "BEST_VECTOR_SCH12";
    case TAG_BEST_VECTOR_SCHWEFEL_2_21:
        return "BEST_VECTOR_SCH221";
    case TAG_BEST_VECTOR_SCHWEFEL_2_22:
        return "BEST_VECTOR_SCH222";
    case TAG_BEST_VECTOR_ROSENBROCK:
        return "BEST_VECTOR_ROSENBROCK";
    case TAG_BEST_VECTOR_DIXON_PRICE:
        return "BEST_VECTOR_DIXON";
    case TAG_BEST_VECTOR_RASTRIGIN:
        return "BEST_VECTOR_RASTRIGIN";
    case TAG_BEST_VECTOR_ACKLEY:
        return "BEST_VECTOR_ACKLEY";

    // ---------------- Final Cost ----------------
    case TAG_FINAL_COST_SPHERE:
        return "FINAL_COST_SPHERE";
    case TAG_FINAL_COST_SCHWEFEL_1_2:
        return "FINAL_COST_SCH12";
    case TAG_FINAL_COST_SCHWEFEL_2_21:
        return "FINAL_COST_SCH221";
    case TAG_FINAL_COST_SCHWEFEL_2_22:
        return "FINAL_COST_SCH222";
    case TAG_FINAL_COST_ROSENBROCK:
        return "FINAL_COST_ROSENBROCK";
    case TAG_FINAL_COST_DIXON_PRICE:
        return "FINAL_COST_DIXON";
    case TAG_FINAL_COST_RASTRIGIN:
        return "FINAL_COST_RASTRIGIN";
    case TAG_FINAL_COST_ACKLEY:
        return "FINAL_COST_ACKLEY";
    case TAG_PADDING:
		return "PADDING_PACKETS";
    case TAG_INIT_POP:
		return "INITIAL_POPULATION";

    default:
        return "UNKNOWN";
    }
}

// --------------------------------------------------------------------------
// CPU-side Chebyshev chaotic sequence generator
// --------------------------------------------------------------------------
void generate_chaos_sequence(double chaos_seq[MAX_GEN], int max_generations)
{
    double x = CHAOS_INIT; // start seed
    const int m = 4;       // Chebyshev order (T_m)
    for (int g = 0; g < max_generations; g++)
    {
        x = cosf(m * acosf(x)); // x_{n+1} = cos(m * arccos(x_n))
        x = fmaxf(fminf(x, 1.0f), -1.0f);
        chaos_seq[g] = x;
    }
}

// --------------------------------------------------------------------------
// Small helper to print function name
// --------------------------------------------------------------------------
const char *func_to_string(CostFunction f)
{
    switch (f)
    {
    case FUNC_SPHERE:
        return "SPHERE";
    case FUNC_SCHWEFEL_1_2:
        return "SCHWEFEL_1_2";
    case FUNC_SCHWEFEL_2_21:
        return "SCHWEFEL_2_21";
    case FUNC_SCHWEFEL_2_22:
        return "SCHWEFEL_2_22";
    case FUNC_ROSENBROCK:
        return "ROSENBROCK";
    case FUNC_DIXON_PRICE:
        return "DIXON_PRICE";
    case FUNC_RASTRIGIN:
        return "RASTRIGIN";
    case FUNC_ACKLEY:
        return "ACKLEY";
    default:
        return "UNKNOWN_FUNC";
    }
}

// --------------------------------------------------------------------------
// Testbench Entry (multi-function testing)
// --------------------------------------------------------------------------
int main()
{
    cout << "\n=== Testbench: DE + Chebyshev Chaos FPGA Kernel (Multi-Function) ===\n";

    // Configuration parameters — simplified test
    const int NUM_DIMENSIONS = 4;
    const int POPULATION_SIZE = 5;
    const int MAX_GENERATIONS = 8;
    const int WORDS_PER_PKT = 8;

    // ----------------------------------------------------------------------
    // Allocate data buffers
    // ----------------------------------------------------------------------
    float parent_pop[MAX_NPOP * MAX_NDIM];
    float mutant_pop[MAX_NPOP * MAX_NDIM];
    float trial_pop[MAX_NPOP * MAX_NDIM];
    float parent_cost[MAX_NPOP];
    float trial_cost[MAX_NPOP];
    float lb[MAX_NDIM];
    float ub[MAX_NDIM];
    double chaos_seq[MAX_GEN];

    // ----------------------------------------------------------------------
    // Initialize problem bounds (constant across functions)
    // ----------------------------------------------------------------------
    for (int d = 0; d < NUM_DIMENSIONS; d++)
    {
        lb[d] = VAR_MIN;
        ub[d] = VAR_MAX;
    }

    // ----------------------------------------------------------------------
    // Generate Chebyshev chaotic sequence (BRAM-resident)
    // ----------------------------------------------------------------------
    generate_chaos_sequence(chaos_seq, MAX_GENERATIONS);

    cout << "\n--- Generated Chebyshev Chaos Sequence ---\n";
    for (int i = 0; i < MAX_GENERATIONS; i++)
        cout << "chaos_seq[" << i << "] = " << fixed << setprecision(6) << chaos_seq[i] << endl;

    // ----------------------------------------------------------------------
    // Loop over all cost functions
    // ----------------------------------------------------------------------
    for (int fi = 0; fi < NUM_FUNCS; fi++)
    {
        CostFunction func_type = func_list[fi];
        cout << "\n====================================================\n";
        cout << " Running function: " << func_to_string(func_type) << "\n";
        cout << "====================================================\n";

        // (Re)initialize deterministic population for reproducibility
        for (int i = 0; i < POPULATION_SIZE * NUM_DIMENSIONS; i++)
        {
            parent_pop[i] = VAR_MIN + ((float)(i % 10) / 10.0f) * (VAR_MAX - VAR_MIN);
            mutant_pop[i] = 0.0f;
            trial_pop[i] = 0.0f;
        }

        // Initialize costs using evalfunc for the selected function
        for (int i = 0; i < POPULATION_SIZE; i++)
        {
            const float *vec_ptr = &parent_pop[i * NUM_DIMENSIONS];
            parent_cost[i] = evalfunc(vec_ptr, NUM_DIMENSIONS, func_type);
            trial_cost[i] = parent_cost[i];
        }

        // Create a fresh stream for this function run
        hls::stream<AXI_VAL> out_stream;

        // ------------------------------------------------------------------
        // FPGA–CPU Iteration Loop (simulate runs up to MAX_GENERATIONS)
        // ------------------------------------------------------------------
        for (int gen = 0; gen < MAX_GENERATIONS; gen++)
        {
        	unsigned int run_seed = (unsigned int)time(nullptr) ^ 0xA5A5A5A5u;

            // Run FPGA kernel (with func_type passed)
        	de_cheb_chaos_fpga(
        	    out_stream,
        	    parent_pop,
        	    mutant_pop,
        	    trial_pop,
        	    parent_cost,
        	    trial_cost,
        	    lb,
        	    ub,
        	    chaos_seq,
        	    NUM_DIMENSIONS,
        	    POPULATION_SIZE,
        	    gen + 1,  // run up to current generation
        	    WORDS_PER_PKT,
        	    run_seed,         // <-- ADD THIS (new seed)
				fi,
        	    BETA_MIN,
        	    BETA_MAX,
        	    PCR
        	);

            // CPU-side evaluation for the new trial population (optional verification)
            for (int i = 0; i < POPULATION_SIZE; i++)
            {
                const float *tvec = &trial_pop[i * NUM_DIMENSIONS];
                trial_cost[i] = evalfunc(tvec, NUM_DIMENSIONS, func_type);
            }

            // Note: the DUT updates parent_pop/parent_cost in-place, so the host
            // will see those changes in the next iteration.
        }

        // ------------------------------------------------------------------
        // Display streamed debug outputs for this function
        // ------------------------------------------------------------------
        cout << "\n--- AXI Stream Output (Debug for " << func_to_string(func_type) << ") ---\n";
        cout << left
             << setw(8) << "Gen"
             << setw(20) << "Tag"
             << setw(16) << "Value"
             << setw(8) << "TLAST"
             << endl;
        cout << string(60, '-') << endl;

        int word_counter = 0, packet_counter = 0;

        while (!out_stream.empty())
        {
            AXI_VAL pkt = out_stream.read();
            ap_uint<64> data = pkt.data;

            uint32_t raw_val = data.range(31, 0);
            uint8_t tag = data.range(39, 32);
            uint16_t gen = data.range(55, 40);
            uint8_t half_flag = data.range(56, 56);

            static uint32_t lo_buf = 0;
            static bool waiting_for_hi = false;

            if (tag == TAG_PADDING) {
                cout << "PADDING packet\n";
            }
            else if (half_flag == 0) {
                // ----------------------------------------------------
                // FLOAT PACKET (best vector elements)
                // ----------------------------------------------------
                union { uint32_t i; float f; } bits;
                bits.i = raw_val;

                cout << setw(8) << gen
                     << setw(28) << tag_to_string(tag)
                     << setw(18) << fixed << setprecision(6) << bits.f
                     << setw(8) << (int)pkt.last
                     << endl;
            }
            else {
                // ----------------------------------------------------
                // SCALED COST 64-bit SPLIT PACKET: HALF_LO or HALF_HI
                // ----------------------------------------------------
                if (half_flag == 0) {
                    // Should never happen now—kept for safety
                }

                if (half_flag == 0) {
                    lo_buf = raw_val;
                    waiting_for_hi = true;
                }
                else if (half_flag == 1 && waiting_for_hi) {

                    uint32_t hi = raw_val;
                    waiting_for_hi = false;

                    uint64_t full = ((uint64_t)hi << 32) | lo_buf;
                    double cost = (double)full / (double)COST_SCALE;

                    cout << setw(8) << gen
                         << setw(28) << tag_to_string(tag)
                         << setw(18) << scientific << setprecision(12) << cost
                         << setw(8) << (int)pkt.last
                         << endl;
                }
            }

            // Handle TLAST
            if (pkt.last == 1) {
                packet_counter++;
                cout << "---- End of Packet " << packet_counter << " ----\n";
            }

        }

        cout << string(60, '-') << endl;
        cout << "\nTotal Packets Received for " << func_to_string(func_type) << ": " << packet_counter << endl;

        // ------------------------------------------------------------------
        // Final verification for this function
        // ------------------------------------------------------------------
        cout << "\nFinal Parent Costs (" << func_to_string(func_type) << "):" << endl;
        for (int i = 0; i < POPULATION_SIZE; i++)
            cout << "  parent_cost[" << i << "] = " << fixed << setprecision(6) << parent_cost[i] << endl;

        float global_best_cost = *min_element(parent_cost, parent_cost + POPULATION_SIZE);
        cout << "\nFinal Global Best Cost (" << func_to_string(func_type) << "): " << global_best_cost << endl;
        cout << "=== Completed test for " << func_to_string(func_type) << " ===\n";
    }

    cout << "\n=== All Function Tests Complete ===\n";
    return 0;
}
