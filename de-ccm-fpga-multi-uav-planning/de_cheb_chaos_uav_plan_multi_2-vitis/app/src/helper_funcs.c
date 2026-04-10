//  helper_funcs.c
#include "helper_funcs.h"
#include "debug_tag.h"

const char* get_tag_name(uint8_t tag)
{
    switch ((enum DebugTag)tag)
    {
        // --- AXI-Lite ---
        case TAG_DEBUG_AXILITE_SIGNAL_START: return "AXI_LITE_START";
        case TAG_DEBUG_AXILITE_SIGNAL_END:   return "AXI_LITE_END";

        // --- Input (Ingress) ---
        case TAG_WAYPOINT_PKT_1_IN: return "WP_PKT1_IN";
        case TAG_WAYPOINT_PKT_2_IN: return "WP_PKT2_IN";
        case TAG_WAYPOINT_PKT_3_IN: return "WP_PKT3_IN";
        case TAG_WAYPOINT_PKT_4_IN: return "WP_PKT4_IN";
        case TAG_CHAOS_IN:          return "CHAOS_IN";
        case TAG_DIMENSIONS_IN:     return "DIM_IN";
        case TAG_GEN_SEED_IN:       return "GEN_SEED_IN";
        case TAG_POP_SEED_IN:       return "POP_SEED_IN";

        // --- Population Types ---
        case TAG_PARENT_POP: return "PARENT_POP";
        case TAG_MUTANT_POP: return "MUTANT_POP";
        case TAG_TRIAL_POP:  return "TRIAL_POP";

        // --- Coordinates ---
        case TAG_START_X_FINAL:  return "START_X";
        case TAG_START_Y_FINAL:  return "START_Y";
        case TAG_TARGET_X_FINAL: return "TARGET_X";
        case TAG_TARGET_Y_FINAL: return "TARGET_Y";

        // --- DE Parameters ---
        case TAG_BETA_MIN: return "BETA_MIN";
        case TAG_BETA_MAX: return "BETA_MAX";
        case TAG_PCR:      return "PCR";

        // --- System Parameters ---
        case TAG_NUM_WAYPOINTS:      return "NUM_WAYPOINTS";
        case TAG_NUM_DIMENSIONS:     return "NUM_DIMENSIONS";
        case TAG_NUM_GENERATIONS:    return "NUM_GENERATIONS";
        case TAG_POPULATION_SIZE:    return "POP_SIZE";
        case TAG_MAX_POINTS_PER_DIM: return "PTS_PER_DIM";
        case TAG_NUM_GEN_SEEDS:      return "NUM_GEN_SEEDS";
        case TAG_NUM_POP_SEEDS:      return "NUM_POP_SEEDS";
        case TAG_WORDS_PER_PKT:      return "WORDS_PER_PKT";

        // --- Seeds ---
        case TAG_DEBUG_SEEDS_START: return "SEEDS_START";
        case TAG_GEN_SEED:          return "GEN_SEED";
        case TAG_POP_SEED:          return "POP_SEED";
        case TAG_DEBUG_SEEDS_END:   return "SEEDS_END";

        // --- Waypoints ---
        case TAG_DEBUG_WAYPOINTS_START: return "WP_START";
        case TAG_DEBUG_WAYPOINTS_END:   return "WP_END";
        case TAG_WAYPOINT_COORD_X:      return "WP_COORD_X";
        case TAG_WAYPOINT_COORD_Y:      return "WP_COORD_Y";
        case TAG_WAYPOINT_DIM_LOC_ID_POINTS_IN_DIM: return "WP_META";
        case TAG_WAYPOINT_X: return "WP_X";
        case TAG_WAYPOINT_Y: return "WP_Y";

        // --- Initialization ---
        case TAG_DEBUG_INIT_POP_START: return "INIT_POP_START";
        case TAG_DEBUG_INIT_POP_END:   return "INIT_POP_END";
        case TAG_INIT_POP:             return "INIT_POP";

        // --- Individuals ---
        case TAG_INDIVIDUAL_START: return "IND_START";
        case TAG_INDIVIDUAL_END:   return "IND_END";

        // --- GENERATION (IMPORTANT FOR YOU) ---
        case TAG_DEBUG_GEN_START: return "GEN_START";
        case TAG_DEBUG_GEN_END:   return "GEN_END";

        // --- BEST (still defined but not used in new protocol) ---
        case TAG_DEBUG_BEST_START: return "BEST_START";
        case TAG_DEBUG_BEST_END:   return "BEST_END";

        // --- Old (can keep or ignore) ---
        case TAG_BEST_INDIVIDUAL_GENE: return "BEST_GENE";
        case TAG_BEST_INDIVIDUAL_COST: return "BEST_COST";

        // --- Fitness ---
        case TAG_FITNESS_VALUE: return "FITNESS";
        case TAG_DIMENSION_ID:  return "DIM_ID";
        case TAG_LOCAL_ID:      return "LOCAL_ID";

        // --- Dimensions ---
        case TAG_DIMENSION_MIN: return "DIM_MIN";
        case TAG_DIMENSION_MAX: return "DIM_MAX";

        // --- Connectivity ---
        case TAG_CONNSTR_DIMID_LOCID_ISCORN: return "CONN_CORN";
        case TAG_CONN_STR_DIM_ID_LOC_ID:     return "CONN_STR";
        case TAG_DEBUG_GENERATE_INIDIVIDUAL: return "GEN_INDIV";
        case TAG_DEBUG_NEIGHBOR_FOUND:       return "NEIGHBOR";
        case TAG_DEBUG_WEIGHTED_RESULT:      return "WEIGHTED";

        // --- Counters ---
        case TAG_NUM_WP_LOADED:         return "WP_LOADED";
        case TAG_NUM_CHAOS_LOADED:      return "CHAOS_LOADED";
        case TAG_NUM_DIMENSIONS_LOADED: return "DIM_LOADED";
        case TAG_NUM_GEN_SEEDS_LOADED:  return "GEN_SEED_LOADED";
        case TAG_NUM_POP_SEEDS_LOADED:  return "POP_SEED_LOADED";

        // --- Debug Sections ---
        case TAG_DEBUG_POINTS_START:     return "PTS_START";
        case TAG_DEBUG_POINTS_END:       return "PTS_END";
        case TAG_DEBUG_DIMENSIONS_START: return "DIM_START";
        case TAG_DEBUG_DIMENSIONS_END:   return "DIM_END";

        // --- Utility ---
        case TAG_PROOF_VALUE:   return "PROOF";
        case TAG_RECEIVED_WORDS: return "WORDS";
        case TAG_PADDING:        return "PADDING";
        case TAG_CLEAR_STREAM:   return "CLEAR";
        case TAG_UNKNOWN:        return "UNKNOWN";

        default:
            return "INVALID_TAG";
    }
}



void print_connectivity_binary(uint32_t conn) {
    char bin_str[26]; // 25 bits + null terminator
    bin_str[25] = '\0';

    for (int i = 0; i < 25; i++) {
        // Check bit (24 - i) to print from MSB to LSB
        if (conn & (1 << (24 - i))) {
            bin_str[i] = '1';
        } else {
            bin_str[i] = '0';
        }
    }
    xil_printf(" | Bin: %s", bin_str);
}

u32 get_time_seed() {
  uint64_t cnt;
  asm volatile("mrs %0, cntvct_el0" : "=r"(cnt)); // Read 64-bit virtual counter
  return (u32)cnt;                                // Use lower 32 bits
}

double compute_T0_equivalent(double cpu_timer_frequency)
{
    double x = 0.55;

    uint64_t start = read_cpu_counter();

    for (int i = 0; i < 1000000; i++)
    {
        x = x + x;
        x = x / 2.0;
        x = x * x;
        x = sqrt(x);
        x = log(x);
        x = exp(x);
        x = x / (x + 2.0);
    }

    uint64_t end = read_cpu_counter();

    double cycles = (double)(end - start);
    return cycles / cpu_timer_frequency;  // convert to seconds

}

/* --------------------------------------------------------------------------
 * Utility: CPU cycle counter
 * -------------------------------------------------------------------------- */
uint64_t read_cpu_counter()
{
  uint64_t cnt;
  asm volatile("mrs %0, cntvct_el0" : "=r"(cnt));
  return cnt;
}


