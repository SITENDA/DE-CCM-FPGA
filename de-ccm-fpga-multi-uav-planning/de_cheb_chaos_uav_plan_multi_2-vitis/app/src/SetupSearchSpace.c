#include "SetupSearchSpace.h"
#include "GenerateCornerWaypoints.h"
#include "slices.h"


int setup_search_space(
    unsigned int* num_obstacles,
    unsigned int* num_vertices,
    unsigned int* num_dimensions
    )
{
    xil_printf("\r\n[2] Loading & Verifying OBS.BIN → DDR...\r\n");

    *num_obstacles = VerifyObstaclesBinFileContent(
        &obsfile,                        // FIL*
        obsFileName,                     // filename
        buffer,                          // read buffer
        CHUNK_SIZE,                      // chunk size
        MAX_OBSTACLES_FILE_SIZE_BYTES,   // max file size
        OBSTACLES_DDR_BASE,               // DDR destination
        num_vertices
    );

    if (num_obstacles < 0) {
        xil_printf("❌ Obstacle verification failed.\r\n");
        return XST_FAILURE;
    } else if (*num_obstacles > MAX_POLYGONS) {
        xil_printf("❌ Too many obstacles: %d (max allowed %d)\r\n",
                num_obstacles,
                MAX_POLYGONS);
        return XST_FAILURE;
    }

    xil_printf("✅ Obstacles Loaded: %d geometries\r\n", num_obstacles);

    RotateObstaclesFromCSV(
        OBS_REC_CSV,
        OBS_ROT_CSV,
        ROT_META,
        global_start_x,
        global_start_y,
        global_target_x,
        global_target_y,
        &rotated_start_x,
        &rotated_start_y,
        &rotated_target_x,
        &rotated_target_y
    );

    TranslateRotatedSpaceToLocalOrigin(
        OBS_ROT_CSV,
        OBS_LOC_CSV,
        LOC_META,
        g_polygon_vertices,
        g_polygon_ranges,
        &g_total_vertices,
        &g_total_geometries,

        rotated_start_x,
        rotated_start_y,
        rotated_target_x,
        rotated_target_y,

        PADDING_AT_BOUNDARY,
        
        &local_start_x,
        &local_start_y,
        &local_target_x,
        &local_target_y
    );

    g_num_corners = GenerateCornerWaypoints(
        g_polygon_vertices,
        g_total_vertices,
        g_corner_waypoints,
        MAX_VERTICES,
        CORNER_OFFSET
    );

    xil_printf("✅ Generated %u corner waypoints at 5m offset.\r\n", g_num_corners);

    FindRotatedRectangularBoundaryFromDDR(
        &fatfs,
        g_polygon_vertices,
        g_total_vertices,
        LOC_BOUNDS_CSV,
        LOC_BOUNDS_BIN,
        PADDING_AT_BOUNDARY,
        &boundary_min_x,
        &boundary_min_y,
        &boundary_max_x,
        &boundary_max_y
    );

    xil_printf("Finished finding rotated boundary.\r\n");

    // NEW approach: Dimension count is adaptive based on corners
    *num_dimensions = PartitionDimensionsByWaypoints(boundary_min_x, boundary_max_x, g_corner_waypoints, g_num_corners, dimensions, MAX_DIMENSIONS);

    if (*num_dimensions < 0) {
        xil_printf("❌ Failed to partition dimensions.\r\n");
    } else {
        xil_printf("✅ Adaptive partitioning created %d dimensions.\r\n", *num_dimensions);
    }

    xil_printf("Finished partitioning search space into dimensions %d.\r\n", *num_dimensions);

    // NEW: Map to PL structures
    MapWaypointsToPlFormat(dimensions, *num_dimensions, g_corner_waypoints, g_num_corners, g_pl_dimensions, g_pl_waypoints, MAX_POINTS_PER_DIM);

    xil_printf("✅ Mapped Corner Waypoints to PL Format. Total Waypoints: %u\r\n", g_num_corners);

    // 2. Fill the gaps to ensure exactly 32 points per dimension
    // Pass the DDR buffers containing obstacles and their pre-calculated ranges
    TopUpDimensionsWithPoisson(
        g_pl_dimensions, 
        g_pl_waypoints, 
        boundary_min_y, 
        boundary_max_y,
        g_polygon_vertices, 
        g_polygon_ranges,   
        g_total_geometries  // <--- USE THIS VARIABLE
    );

    // Verify
    xil_printf("Final waypoint check: Dim[0] has %d points.\r\n", g_pl_dimensions[0].num_waypoints);

    // Replace previous TopUp call with:
    ValidateAndTopUpConnectivity(
        g_pl_dimensions, 
        g_pl_waypoints, 
        boundary_min_y, 
        boundary_max_y,
        g_polygon_vertices, 
        g_polygon_ranges,   
        g_total_geometries,
        local_target_x,     // Target X for the final dimension
        local_target_y,     // Target Y for the final dimension
        *num_dimensions
    );

    GeneratePlConnectivityStrings(
        g_pl_dimensions,
        g_pl_waypoints,
        *num_dimensions,
        g_polygon_vertices,
        g_polygon_ranges,
        g_total_geometries
    );

    xil_printf("Finished generating connectivity strings.\r\n");


    return XST_SUCCESS;
}