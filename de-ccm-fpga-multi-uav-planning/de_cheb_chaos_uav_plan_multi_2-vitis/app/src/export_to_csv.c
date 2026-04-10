#include "export_to_csv.h"

int export_to_csv(unsigned int num_dimensions)
{
    // 2. Generate and export sample test paths to CSV for visualization
    // This uses the newly generated connectivity strings to simulate HLS path generation
    ExportTestPathsToCSV(
        PATH_TEST_CSV,       // Filename on SD Card (ensure 8.3 format)
        g_pl_waypoints,         // PS_Waypoint array containing the bitmasks
        num_dimensions,                       // Total dimensions
        10                // Generate 10 sample individuals to plot
    );
    
    xil_printf("Finished exporting dims and rows to csv.\r\n");

    // // xil_printf("\r\n--- Dimension Waypoint Distribution ---\r\n");
    // uint32_t check_total_wpts = 0;

    // for (unsigned int d = 0; d < num_dimensions; d++) {
    //     // Accessing the PS-side PL-compatible structure
    //     uint8_t count = g_pl_dimensions[d].num_waypoints;
        
    //     xil_printf("Dimension [%3d]: %2d waypoints ", d, count);

    //     print_double("(Range: ", (double)g_pl_dimensions[d].min_val);
    //     print_double(" to ", (double)g_pl_dimensions[d].max_val);
    //     xil_printf(")\r\n");
        
    //     check_total_wpts += count;
    // }

    // xil_printf("---------------------------------------\r\n");
    // xil_printf("Total Waypoints across all dims: %u\r\n", check_total_wpts);

    // uint32_t expected_total = num_dimensions * MAX_POINTS_PER_DIM;

    // if (check_total_wpts != expected_total) {
    //     xil_printf("❌ ERROR: Expected %u waypoints but got %u\r\n",
    //                 expected_total, check_total_wpts);
    // } else {
    //     xil_printf("✅ All waypoints correctly filled (32 per dimension).\r\n");
    // }

    
    // --- FINAL EXPORTS ---
    xil_printf("\r\n[Final Export] Saving PL-ready data to SD card...\r\n");

    // 1. Export the full set of 32 waypoints per dimension (Corner + Poisson)
    ExportAllWaypointsToCSV(FINAL_WPTS_CSV, g_pl_waypoints, num_dimensions);

    // 2. Export the dimension metadata (matches PL ap_uint<128> Dimension layout)
    ExportDimensionMetadataToCSV(FINAL_DIMS_CSV, g_pl_dimensions, num_dimensions);

    xil_printf("✅ All search space data successfully archived to SD.\r\n");

    return XST_SUCCESS;

}

/**
 * Exports all PL-formatted waypoints (Corner + Poisson) to CSV.
 * Strides through the array in blocks of 32.
 */
int ExportAllWaypointsToCSV(
    const char *filename,
    PS_Waypoint *wpts,
    uint32_t num_dims
) {
    FIL file;
    FRESULT res;

    res = f_open(&file, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) {
        xil_printf("❌ Cannot create waypoint file %s (%d)\r\n", filename, res);
        return -1;
    }

    // CSV Header: dimension, local_id, x (float), y (float)
    f_printf(&file, "dimension_id,local_id,x,y\r\n");

    for (uint32_t d = 0; d < num_dims; d++) {
        for (uint32_t p = 0; p < MAX_POINTS_PER_DIM; p++) {
            uint32_t idx = (d * MAX_POINTS_PER_DIM) + p;
            
            // Convert back from Q12.4 fixed point to double for CSV readability
            double fx = (double)wpts[idx].x_q12_4 / 16.0;
            double fy = (double)wpts[idx].y_q12_4 / 16.0;

            // f_printf(&file, "%u,%u,%.6f,%.6f\r\n", wpts[idx].dimension_id, wpts[idx].local_id, fx, fy);

            // FORCE export using d and p rather than wpts[idx].dimension_id
        // This guarantees uniqueness in the resulting CSV
        f_printf(&file, "%u,%u,%.6f,%.6f\r\n", d, p, fx, fy);
        }
    }

    f_close(&file);
    xil_printf("✔ Exported all waypoints (32 per dim) → %s\r\n", filename);
    return 0;
}

/**
 * Exports PL Dimension metadata (min, max, and count) to CSV.
 */
/**
 * Exports PL Dimension metadata (min, max, count, and free_ratio) to CSV.
 */
int ExportDimensionMetadataToCSV(
    const char *filename,
    PS_Dimension *dims,
    uint32_t num_dims
) {
    FIL file;
    FRESULT res;

    res = f_open(&file, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) {
        xil_printf("❌ Cannot create dim metadata file %s (%d)\r\n", filename, res);
        return -1;
    }

    // Header (include both raw and float version)
    f_printf(&file, "dim_id,min_x,max_x,wpt_count,free_ratio_q8_8,free_ratio_float\r\n");

    for (uint32_t d = 0; d < num_dims; d++) {

        // Convert Q8.8 → float
        float free_ratio_float = (float)dims[d].free_ratio / 256.0f;

        f_printf(&file, "%u,%.6f,%.6f,%u,%u,%.4f\r\n",
                 dims[d].dimension_id,
                 (double)dims[d].min_val,
                 (double)dims[d].max_val,
                 dims[d].num_waypoints,
                 dims[d].free_ratio,        // raw Q8.8
                 (double)free_ratio_float   // human-readable
        );
    }

    f_close(&file);
    xil_printf("✔ Exported dimension metadata → %s\r\n", filename);

    return 0;
}

void ExportTestPathsToCSV(
    const char *filename,
    PS_Waypoint *wpts_out,
    uint32_t num_dims,
    int num_individuals
) {
    FIL testFile;
    FRESULT res = f_open(&testFile, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) {
        xil_printf("Failed to open %s for path export\r\n", filename);
        return;
    }

    // Write CSV Header
    char buffer[128];
    sprintf(buffer, "Path_ID,Hop,Dim,X,Y\n");
    f_write(&testFile, buffer, strlen(buffer), NULL);

    for (int i = 0; i < num_individuals; i++) {
        int path_indices[MAX_DIMENSIONS];
        int total_hops = GenerateSinglePath_PS(wpts_out, num_dims, path_indices);

        for (int h = 0; h < total_hops; h++) {
            int idx = path_indices[h];
            float x = (float)wpts_out[idx].x_q12_4 / 16.0f;
            float y = (float)wpts_out[idx].y_q12_4 / 16.0f;

            sprintf(buffer, "%d,%d,%d,%.4f,%.4f\n", i, h, h, x, y);
            f_write(&testFile, buffer, strlen(buffer), NULL);
        }
    }

    f_close(&testFile);
    xil_printf("✅ Exported %d test paths to %s\r\n", num_individuals, filename);
}


void save_run_metadata(
    const char *filename,
    u32 time_seed,
    float start_x,
    float start_y,
    float target_x,
    float target_y,
    int num_dimensions,
    uint32_t total_init_words,
    double T0_equivalent,
    uint64_t elapsed_cycles,
    double elapsed_time,
    double normalized_time
)
{
    FIL metafile;
    FRESULT res;

    res = f_open(&metafile, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) {
        xil_printf("❌ Failed to create RUN metadata file (%d)\r\n", res);
        return;
    }

    // --------------------------------------------------
    // WRITE STRUCTURED METADATA
    // --------------------------------------------------
    f_printf(&metafile, "=== RUN METADATA ===\n");

    f_printf(&metafile, "Time Seed: %u\n", time_seed);

    f_printf(&metafile, "\n--- Geometry ---\n");
    f_printf(&metafile, "Start: (%.4f, %.4f)\n", start_x, start_y);
    f_printf(&metafile, "Target: (%.4f, %.4f)\n", target_x, target_y);

    f_printf(&metafile, "\n--- Search Space ---\n");
    f_printf(&metafile, "Num Dimensions: %d\n", num_dimensions);
    f_printf(&metafile, "Init Words: %u\n", total_init_words);

    f_printf(&metafile, "\n--- Timing ---\n");
    f_printf(&metafile, "T0 Equivalent: %.8f\n", T0_equivalent);
    f_printf(&metafile, "Elapsed Cycles: %llu\n", elapsed_cycles);
    f_printf(&metafile, "Elapsed Time (s): %.8f\n", elapsed_time);
    f_printf(&metafile, "Normalized Time: %.8f\n", normalized_time);

    f_printf(&metafile, "\n====================\n");

    f_close(&metafile);

    xil_printf("✅ Run metadata saved to %s\r\n", filename);
}


void build_run_paths(int pop_size, int run_id)
{
    char base_dir[64];

    // Example: 0:/POP_SIZE_16/1
    sprintf(base_dir, "0:/POP_SIZE_%d/%d", pop_size, run_id);

    // Create directories
    f_mkdir("0:/"); // safe
    char pop_dir[64];
    sprintf(pop_dir, "0:/POP_SIZE_%d", pop_size);
    f_mkdir(pop_dir);

    f_mkdir(base_dir);

    // --------------------------------------------------
    // Assign file paths
    // --------------------------------------------------
    sprintf(OBS_REC_CSV,      "%s/OBS_REC.CSV", base_dir);
    sprintf(OBS_ROT_CSV,      "%s/OBS_ROT.CSV", base_dir);
    sprintf(OBS_ROT_BIN,      "%s/OBS_ROT.BIN", base_dir);
    sprintf(ROT_META,         "%s/ROT.MET", base_dir);
    sprintf(OBS_META,         "%s/OBS.MET", base_dir);

    sprintf(OBS_LOC_CSV,      "%s/OBS_LOC.CSV", base_dir);
    sprintf(OBS_LOC_BIN,      "%s/OBS_LOC.BIN", base_dir);
    sprintf(LOC_META,         "%s/LOC.MET", base_dir);

    sprintf(LOC_BOUNDS_CSV,   "%s/BND_LOC.CSV", base_dir);
    sprintf(LOC_BOUNDS_BIN,   "%s/BND_LOC.BIN", base_dir);

    sprintf(DIM_LOC_CSV,      "%s/DIM_LOC.CSV", base_dir);
    sprintf(ROW_LOC_CSV,      "%s/ROW_LOC.CSV", base_dir);

    sprintf(SEARCH_SPACE_CSV, "%s/SPACE.CSV", base_dir);
    sprintf(SEARCH_SPACE_META,"%s/SPACE.MET", base_dir);

    sprintf(FINAL_WPTS_CSV,   "%s/FIN_WPTS.CSV", base_dir);
    sprintf(FINAL_DIMS_CSV,   "%s/FIN_DIM.CSV", base_dir);

    sprintf(CORNERS_LOC_CSV,  "%s/CNR_LOC.CSV", base_dir);

    sprintf(RUN_META,         "%s/RUN.MET", base_dir);

    sprintf(RESULTS_CSV,      "%s/RESULTS.CSV", base_dir);
}