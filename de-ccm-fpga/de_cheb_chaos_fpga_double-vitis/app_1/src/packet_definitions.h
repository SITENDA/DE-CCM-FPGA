#ifndef DEBUG_PACKET_DEFINITIONS_H
#define DEBUG_PACKET_DEFINITIONS_H

#include <stdbool.h>
#include <xil_types.h>
// -----------------------------------------------------------------------------
// Expanded DebugTag Enumeration (Function-Specific Debugging)
// -----------------------------------------------------------------------------
//
// These tags help identify what kind of value is being streamed to the host
// (mutation, chaos, costs, etc.), and — crucially — which cost function it
// corresponds to when running multiple test functions (Sphere, Rosenbrock, etc.)
// -----------------------------------------------------------------------------
enum DebugTag : unsigned int {
    // ----------------------------------------------------------
    // Function-Specific BEST COST Tags
    // ----------------------------------------------------------
    TAG_BEST_COST_SPHERE,        // Best cost (Sphere function)
    TAG_BEST_COST_SCHWEFEL_1_2,  // Best cost (Schwefel 1.2)
    TAG_BEST_COST_SCHWEFEL_2_21, // Best cost (Schwefel 2.21)
    TAG_BEST_COST_SCHWEFEL_2_22, // Best cost (Schwefel 2.22)
    TAG_BEST_COST_ROSENBROCK,    // Best cost (Rosenbrock)
    TAG_BEST_COST_DIXON_PRICE,   // Best cost (Dixon–Price)
    TAG_BEST_COST_RASTRIGIN,
    TAG_BEST_COST_ACKLEY,

    // ----------------------------------------------------------
    // Function-Specific BEST VECTOR Tags
    // ----------------------------------------------------------
    TAG_BEST_VECTOR_SPHERE,        // Best vector (Sphere)
    TAG_BEST_VECTOR_SCHWEFEL_1_2,  // Best vector (Schwefel 1.2)
    TAG_BEST_VECTOR_SCHWEFEL_2_21, // Best vector (Schwefel 2.21)
    TAG_BEST_VECTOR_SCHWEFEL_2_22, // Best vector (Schwefel 2.22)
    TAG_BEST_VECTOR_ROSENBROCK,    // Best vector (Rosenbrock)
    TAG_BEST_VECTOR_DIXON_PRICE,   // Best vector (Dixon–Price)
    TAG_BEST_VECTOR_RASTRIGIN,
    TAG_BEST_VECTOR_ACKLEY,

    // ----------------------------------------------------------
    // Function-Specific FINAL COST Tags
    // ----------------------------------------------------------
    TAG_FINAL_COST_SPHERE,        // Final cost (Sphere)
    TAG_FINAL_COST_SCHWEFEL_1_2,  // Final cost (Schwefel 1.2)
    TAG_FINAL_COST_SCHWEFEL_2_21, // Final cost (Schwefel 2.21)
    TAG_FINAL_COST_SCHWEFEL_2_22, // Final cost (Schwefel 2.22)
    TAG_FINAL_COST_ROSENBROCK,    // Final cost (Rosenbrock)
    TAG_FINAL_COST_DIXON_PRICE,   // Final cost (Dixon–Price)
    TAG_FINAL_COST_RASTRIGIN,
    TAG_FINAL_COST_ACKLEY,

	// ------------------------------------------------------
	// Fallback
	// ------------------------------------------------------
    TAG_PADDING,
    TAG_INIT_POP,
	TAG_UNKNOWN
};


// -----------------------------------------------------------------------------
// Debug Packet Structure (stream word decoded format)
// -----------------------------------------------------------------------------
// typedef struct {
//     float value;   // decoded float value
//     u8    tag;     // data tag (from DebugTag)
//     u32   gen;     // generation index
//     u32 run_index;
// } DebugPacket;

// // Diagnostic struct used in host
// typedef struct {
//     u32 raw_lo;    // raw low 32 bits (float bits)
//     u64 raw;       // full raw 64-bit word
//     u32 value_u32; // same as raw_lo
//     float value;   // converted float
//     u8  tag;       // 8-bit tag
//     u16 gen;       // 15-bit gen
//     u8  run;       // 6-bit run index
// } DebugPacket;

// typedef struct {
//     u64  raw;     // full raw 64-bit packet
//     float value;  // decoded float
//     u8   tag;     // 8-bit tag
//     u32  gen;     // 24-bit generation (or GEN_NONE)
// } DebugPacket;

typedef struct {
    u64 raw;        // full raw 64-bit word
    u32 lo;         // low 32 bits
    u32 hi;         // high 32 bits (if half_hi)
    u8  tag;        // 8-bit tag
    u32 gen;        // 24-bit generation
    u8  half;       // 0 = full/half_lo, 1 = half_hi
    float fvalue;   // only valid for full float packets
    double dvalue;  // reconstructed cost if split packet
    bool is_cost;   // true if this is a split cost value
} DebugPacket;



// -----------------------------------------------------------------------------
// Benchmark Function Type Enumeration
// -----------------------------------------------------------------------------
enum CostFunction {
    FUNC_SPHERE = 1,           // Square function (Sphere)
    FUNC_SCHWEFEL_1_2,         // Schwefel's 1.2
    FUNC_SCHWEFEL_2_21,        // Schwefel's 2.21
    FUNC_SCHWEFEL_2_22,        // Schwefel's 2.22
    FUNC_ROSENBROCK,           // Rosenbrock function
    FUNC_DIXON_PRICE,           // Dixon–Price function
    FUNC_RASTRIGIN,
    FUNC_ACKLEY
};


#endif // DEBUG_PACKET_DEFINITIONS_H
