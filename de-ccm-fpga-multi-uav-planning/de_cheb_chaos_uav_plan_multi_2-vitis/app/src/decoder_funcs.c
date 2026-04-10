//  decoder_funcs.c

#include "decoder_funcs.h"
#include "debug_tag.h"
#include "globals.h"


void decode_population_info_packet(u64 raw) {
    static int last_individual = -1;
    static u8 last_tag = 0;

    u8  individual_id = (u8)(raw & 0xFF);
    u8  local_id      = (u8)((raw >> 8) & 0xFF);
    u8  dimension_id  = (u8)((raw >> 16) & 0xFF);
    u8  pop_type      = (u8)((raw >> 24) & 0xFF); // optional
    bool is_terminal  = (bool)((raw >> 32) & 0x01);
    u8  tag_val       = (u8)((raw >> 56) & 0xFF);

    // Category detection
    const char* category = "UNKNOWN";
    if (pop_type == TAG_PARENT_POP)      category = "PARENT";
    else if (pop_type == TAG_MUTANT_POP) category = "MUTANT";
    else if (pop_type == TAG_TRIAL_POP)  category = "TRIAL";

    if (dimension_id == 0) {
        xil_printf("\r\n[%s] Individual %u:\r\n", category, individual_id);
    }

    // Detect NEW individual OR new category
    if (individual_id != last_individual || tag_val != last_tag) {
        xil_printf("\r\n[%s] Individual %u Path: ", category, individual_id);
        last_individual = individual_id;
        last_tag = tag_val;
    }

    // Print node
    xil_printf("(D:%u, L:%u)", (unsigned int)dimension_id, (unsigned int)local_id);

    if (is_terminal) {
        xil_printf(" [TARGET]\r\n");
    } else {
        xil_printf(" -> ");
    }
}

/**
 * Decodes packet from pack_best_gene:
 * [31:27] - local_id (5 bits)
 * [38:32] - dim_id   (7 bits)
 * [45:39] - individual_id (7 bits)
 * [55:46] - gen_id   (10 bits)
 * [63:56] - TAG_BEST_INDIVIDUAL_GENE
 */
void decode_best_gene_packet(u64 raw) {
    u16 gen_id        = (u16)((raw >> 46) & 0x3FF);
    u8  individual_id = (u8)((raw >> 39) & 0x7F);
    u8  dim_id        = (u8)((raw >> 32) & 0x7F);
    u8  local_id      = (u8)((raw >> 27) & 0x1F);

    // For the first dimension of a generation, print a header
    if (dim_id == 0) {
        xil_printf("[GEN %4u] Best Ind: %3u | Path: ", gen_id, individual_id);
    }

    xil_printf("%u", local_id);

    // Add arrows between nodes, but don't know the max dim here so 
    // we just use a space or arrow.
    xil_printf(" -> ");
}

/**
 * Decodes packet from pack_best_cost:
 * [38:7]  - cost_bits (32 bits)
 * [45:39] - individual_id (7 bits)
 * [55:46] - gen_id   (10 bits)
 * [63:56] - TAG_BEST_INDIVIDUAL_COST
 */
void decode_best_cost_packet(u64 raw) {
    // u16 gen_id        = (u16)((raw >> 46) & 0x3FF);
    // u8  individual_id = (u8)((raw >> 39) & 0x7F);
    
    // Extract the float bits
    u32 cost_bits     = (u32)((raw >> 7) & 0xFFFFFFFF);
    float cost_val    = *((float*)&cost_bits);

    xil_printf(" [DONE] | Cost: ");
    
    // Using your existing float print helper
    int whole = (int)cost_val;
    int thousandths = (int)((cost_val - whole) * 1000);
    if (thousandths < 0) thousandths = -thousandths;
    
    xil_printf("%d.%03d\r\n", whole, thousandths);
}

void decode_single_float_packet(u64 raw, u8 tag) {
    union { u32 i; float f; } conv;
    conv.i = (u32)(raw & 0xFFFFFFFF);
    const char* tag_name = get_tag_name(tag);

    switch (tag) {
        // Integer-based parameters and counters
        case TAG_NUM_WAYPOINTS:
        case TAG_NUM_DIMENSIONS:
        case TAG_NUM_GENERATIONS:
        case TAG_POPULATION_SIZE:
        case TAG_MAX_POINTS_PER_DIM:
        case TAG_NUM_GEN_SEEDS:
        case TAG_NUM_POP_SEEDS:
        case TAG_WORDS_PER_PKT:
        case TAG_NUM_WP_LOADED:
        case TAG_NUM_CHAOS_LOADED:
        case TAG_NUM_DIMENSIONS_LOADED:
        case TAG_NUM_GEN_SEEDS_LOADED:
        case TAG_NUM_POP_SEEDS_LOADED:
        case TAG_PROOF_VALUE:
        case TAG_RECEIVED_WORDS: {
            unsigned int val = (unsigned int)conv.f; 
            xil_printf("  %-25s: %u\r\n", tag_name, val);
            break;
        }

        case TAG_FITNESS_VALUE: {
            xil_printf("  Fitness: ");
            print_float("", conv.f); // Assuming print_float handles precision
            xil_printf("\r\n");
            break;
        }

        case TAG_LOCAL_ID: {
            unsigned int val = (unsigned int)conv.f;
            xil_printf("L%u ", val); 
            break;
        }

        case TAG_DIMENSION_ID: {
            unsigned int val = (unsigned int)conv.f;
            xil_printf("(D%u, ", val); 
            break;
        }
       
        // Real Float-type coordinate/boundary/hyperparameter tags
        case TAG_START_X_FINAL:
        case TAG_START_Y_FINAL:
        case TAG_TARGET_X_FINAL:
        case TAG_TARGET_Y_FINAL:
        case TAG_WAYPOINT_X:
        case TAG_WAYPOINT_Y:
        case TAG_BETA_MIN:
        case TAG_BETA_MAX:
        case TAG_PCR:
            print_float(tag_name, conv.f);
            xil_printf("\r\n");
            break;

        case TAG_DIMENSION_MAX:
            print_float(", Max: ", conv.f);
            xil_printf("\r\n");
            break;

        case TAG_DIMENSION_MIN:
            print_float("  Min: ", conv.f); 
            break;

        case TAG_WAYPOINT_COORD_X:
            print_float("  Coord: (", conv.f);
            xil_printf(", "); 
            break;

        case TAG_WAYPOINT_COORD_Y:
            print_float("", conv.f);
            xil_printf(") "); 
            break;

        default:
            xil_printf("  %s: [Raw 0x%08x | Float: ", tag_name, conv.i);
            int w = (int)conv.f;
            int t = (int)((conv.f - w) * 1000);
            xil_printf("%d.%03d]\r\n", w, (t < 0 ? -t : t));
            break;
    }
}

void decode_packed_individual(u64 packed_words[10],
                              u16 gen_id,
                              int num_dimensions)
{
    int bit_pos = 0;
    int word_idx = 0;
    u64 current_word = packed_words[0];

    for (int d = 0; d < num_dimensions; d++)
    {
        uint8_t gene;

        if (bit_pos <= 59)
        {
            gene = (uint8_t)((current_word >> bit_pos) & 0x1F);
            bit_pos += 5;
        }
        else
        {
            int bits_in_current = 64 - bit_pos;

            u64 part1 = (current_word >> bit_pos) & ((1ULL << bits_in_current) - 1);

            word_idx++;
            current_word = packed_words[word_idx];

            u64 part2 = current_word & ((1ULL << (5 - bits_in_current)) - 1);

            gene = (uint8_t)((part2 << bits_in_current) | part1);

            bit_pos = 5 - bits_in_current;
        }

        last_genes[d] = gene;
    }

    last_num_dims = num_dimensions;
    last_gen_id = gen_id;
}
float q12_4_to_float(uint16_t val)
{
    return ((float)val) / 16.0f;
}



// void decode_packed_individual(u64 packed_words[10],
//                               u16 gen_id,
//                               int num_dimensions)
// {
//     xil_printf("[GEN %4u] Best Path: ", gen_id);

//     int bit_pos = 0;
//     int word_idx = 0;

//     u64 current_word = packed_words[0];

//     for (int d = 0; d < num_dimensions; d++)
//     {
//         u8 gene;

//         if (bit_pos <= 59)
//         {
//             gene = (u8)((current_word >> bit_pos) & 0x1F);
//             bit_pos += 5;
//         }
//         else
//         {
//             int bits_in_current = 64 - bit_pos;

//             u64 part1 = (current_word >> bit_pos) & ((1ULL << bits_in_current) - 1);

//             word_idx++;
//             current_word = packed_words[word_idx];

//             u64 part2 = current_word & ((1ULL << (5 - bits_in_current)) - 1);

//             gene = (u8)((part2 << bits_in_current) | part1);

//             bit_pos = 5 - bits_in_current;
//         }

//         xil_printf("%u", gene);

//         if (d < num_dimensions - 1)
//             xil_printf(" -> ");
//     }

//     xil_printf("\r\n");
// }

void build_dimension_offsets(unsigned int num_dimensions)
{
    dim_offsets[0] = 0;

    for (unsigned int d = 1; d < num_dimensions; d++) {
        dim_offsets[d] = dim_offsets[d-1] + g_pl_dimensions[d-1].num_waypoints;
    }
}

float compute_path_distance(uint8_t genes[], int num_dimensions)
{
    float total = 0.0f;

    for (int d = 0; d < num_dimensions - 1; d++)
    {
        uint32_t idx_curr = dim_offsets[d] + genes[d];
        uint32_t idx_next = dim_offsets[d+1] + genes[d+1];

        PS_Waypoint *wp1 = &g_pl_waypoints[idx_curr];
        PS_Waypoint *wp2 = &g_pl_waypoints[idx_next];

        float x1 = q12_4_to_float(wp1->x_q12_4);
        float y1 = q12_4_to_float(wp1->y_q12_4);

        float x2 = q12_4_to_float(wp2->x_q12_4);
        float y2 = q12_4_to_float(wp2->y_q12_4);

        float dx = x2 - x1;
        float dy = y2 - y1;

        total += (dx*dx + dy*dy); // same as FPGA
    }

    return total;
}

void log_generation_to_file(u16 gen_id,
                           uint8_t genes[],
                           int num_dimensions,
                           float distance,
                           int population_size)   // ✅ NEW PARAM
{
    static FIL file;
    static int initialized = 0;
    static int last_pop_size = -1;

    char filename[64];

    // --------------------------------------------------
    // Reinitialize file if population size changes
    // --------------------------------------------------
    if (!initialized || last_pop_size != population_size) {

        // Close previous file if open
        if (initialized) {
            f_close(&file);
        }

        // Create filename like RESULTS_POP_50.CSV
        sprintf(filename, RESULTS_CSV, population_size);

        f_open(&file, filename, FA_CREATE_ALWAYS | FA_WRITE);
        f_printf(&file, "GEN,PATH,FITNESS\n");

        initialized = 1;
        last_pop_size = population_size;
    }

    // --------------------------------------------------
    // Logging content (UNCHANGED)
    // --------------------------------------------------
    f_printf(&file, "%u,", gen_id);

    for (int d = 0; d < num_dimensions; d++)
    {
        uint32_t idx = dim_offsets[d] + genes[d];
        PS_Waypoint *wp = &g_pl_waypoints[idx];

        float x = q12_4_to_float(wp->x_q12_4);
        float y = q12_4_to_float(wp->y_q12_4);

        f_printf(&file, "(%.2f:%.2f)", x, y);

        if (d < num_dimensions - 1)
            f_printf(&file, "->");
    }

    f_printf(&file, ",%.6f\n", distance);

    f_sync(&file); // flush to SD
}