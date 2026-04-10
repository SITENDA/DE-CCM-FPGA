//  bin_file_to_ddr.c

#include "bin_file_to_ddr.h"
#include "globals.h"
#include <xil_printf.h>

/* --------------------------------------------------------------------------
 * Utility: CRC32 for verification
 * -------------------------------------------------------------------------- */
uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t len) {
  crc = ~crc;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int j = 0; j < 8; j++)
      crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
  }
  return ~crc;
}


/*****************************************************************************/
/**
 * List files on SD1 (non-recursive)
 *****************************************************************************/
void ListFilesOnSD(const TCHAR *path) {
  FRESULT fr;
  DIR dir;
  FILINFO fno;

#if _USE_LFN
  static char lfn[_MAX_LFN + 1];
  fno.lfname = lfn;
  fno.lfsize = sizeof(lfn);
#endif

  fr = f_opendir(&dir, path);
  if (fr == FR_OK) {
    for (;;) {
      fr = f_readdir(&dir, &fno);
      if (fr != FR_OK || fno.fname[0] == 0)
        break;

#if _USE_LFN
      char *fn = *fno.lfname ? fno.lfname : fno.fname;
#else
      char *fn = fno.fname;
#endif

      if (fno.fattrib & AM_DIR)
        xil_printf("  [DIR]  %s\r\n", fn);
      else
        xil_printf("  [FILE] %-20s %lu bytes\r\n", fn, (u32)fno.fsize);
    }
    f_closedir(&dir);
  } else {
    xil_printf("  Failed to open directory (%d)\r\n", fr);
  }
}




int VerifyObstaclesBinFileContent(
    FIL *file,
    const char *filename,
    BYTE *buffer,
    uint32_t chunk_size,
    uint32_t max_file_size_bytes,
    uint32_t ddr_base_addr,
    unsigned int *num_vertices)
{
    FRESULT res;
    UINT numRead;
    uint32_t totalBytes = 0;
    uint32_t fileSize;
    uint32_t crc_sd = 0;

    xil_printf("\r\n===============================================\r\n");
    xil_printf(" 🔹 Verifying Obstacles BIN Content (DOUBLE)\r\n");
    xil_printf("===============================================\r\n");

    // f_mount(fatfs, "0:/", 1);

    res = f_open(file, filename, FA_READ);
    if (res != FR_OK) {
        xil_printf("❌ Cannot open %s (Error: %d)\r\n", filename, res);
        return -1;
    }

    fileSize = (uint32_t)f_size(file);

    if (fileSize > max_file_size_bytes) {
        xil_printf("⚠️ File too large! Truncating.\r\n");
        fileSize = max_file_size_bytes;
    }

    xil_printf("📦 File Size: %u bytes\r\n", fileSize);

    // ----------------------------------------
    // SD → DDR COPY
    // ----------------------------------------

    while (totalBytes < fileSize) {

        UINT bytesRemaining = fileSize - totalBytes;
        UINT toRead = (bytesRemaining > chunk_size)
                          ? chunk_size
                          : bytesRemaining;

        res = f_read(file, buffer, toRead, &numRead);

        if (res != FR_OK || numRead == 0) {
            xil_printf("❌ SD Read Error\r\n");
            break;
        }

        memcpy((void *)((UINTPTR)ddr_base_addr + totalBytes), buffer, numRead);

        crc_sd = crc32_update(crc_sd, buffer, numRead);
        totalBytes += numRead;
    }

    f_close(file);

    uint32_t crc_ddr = crc32_update(0, (const uint8_t *)((UINTPTR)ddr_base_addr), totalBytes);

    if (crc_sd != crc_ddr) {
        xil_printf("❌ CRC Mismatch!\r\n");
        return -1;
    }

    xil_printf("✅ CRC Verified: 0x%08X\r\n", crc_sd);

    // ----------------------------------------
    // PARSE GEOMETRIES (DOUBLE SAFE)
    // ----------------------------------------

    uint8_t *ptr = (uint8_t *)((UINTPTR)ddr_base_addr);
    uint8_t *end = ptr + totalBytes;

    uint32_t geom_count = 0;
    uint32_t total_vertices = 0;

    FIL csv_file;

    res = f_open(&csv_file, OBS_REC_CSV, FA_CREATE_ALWAYS | FA_WRITE);

    if (res != FR_OK) {
        xil_printf("❌ Could not create %s (%d)\r\n",OBS_REC_CSV, res);
        return -1;
    }

    f_printf(&csv_file,
             "geom_id,geom_type,vertex_id,x,y\r\n");

    while (ptr < end) {

        uint8_t geom_type = *ptr++;
        
        uint16_t vertex_count;
        memcpy(&vertex_count, ptr, sizeof(uint16_t));
        ptr += sizeof(uint16_t);

        geom_count++;
        total_vertices += vertex_count;

        // if (geom_count <= MAX_OBS_PRINT) {
        //     xil_printf("\r\nGeometry %u | Type: %u | Vertices: %u\r\n",
        //                geom_count, geom_type, vertex_count);
        // }

        for (uint16_t v = 0; v < vertex_count; v++) {

            double x, y;

            memcpy(&x, ptr, sizeof(double));
            ptr += sizeof(double);

            memcpy(&y, ptr, sizeof(double));
            ptr += sizeof(double);

            // if (geom_count <= MAX_OBS_PRINT) {
            //     xil_printf("   V%u: (", v);
            //     print_double("", x);
            //     print_double(", ", y);
            //     xil_printf(")\r\n");
            // }

            f_printf(&csv_file,
                     "%u,%u,%u,%.12lf,%.12lf\r\n",
                     geom_count,
                     geom_type,
                     v,
                     x,
                     y);
        }
    }

    f_close(&csv_file);
    *num_vertices = total_vertices;

    xil_printf("\r\n===============================================\r\n");
    xil_printf("📊 Parsed Geometries: %u\r\n", geom_count);
    xil_printf("📊 Total Vertices:    %u\r\n", total_vertices);
    xil_printf("📄 Reconstruction file: %s\r\n", OBS_REC_CSV);
    xil_printf("===============================================\r\n");

    save_obstacle_metadata(
    OBS_META,
    geom_count,
    total_vertices,
    fileSize,
    crc_sd
);

    return geom_count;
}


int RotateObstaclesFromCSV(
    const char *input_csv,
    const char *output_csv,
    const char *metadata_file,

    double start_x,
    double start_y,
    double target_x,
    double target_y,

    double *rotated_out_start_x,
    double *rotated_out_start_y,
    double *rotated_out_target_x,
    double *rotated_out_target_y)
{
    FIL in_file, out_csv, meta;
    FRESULT res;

    char line[CSV_LINE_MAX];

    xil_printf("\r\n=====================================\r\n");
    xil_printf(" 🔹 Rotating Mission Space (CSV ONLY)\r\n");
    xil_printf("=====================================\r\n");

    // --------------------------------------------
    // 1️⃣ Compute rotation
    // --------------------------------------------
    double dx = target_x - start_x;
    double dy = target_y - start_y;

    double angle = atan2(dy, dx);
    double rotation = -angle;

    double cos_theta = cos(rotation);
    double sin_theta = sin(rotation);

    // --------------------------------------------
    // Compute rotated start and target
    // --------------------------------------------
    *rotated_out_start_x = start_x;
    *rotated_out_start_y = start_y;

    double t_xt = target_x - start_x;
    double t_yt = target_y - start_y;

    double t_xr = t_xt * cos_theta - t_yt * sin_theta;
    double t_yr = t_xt * sin_theta + t_yt * cos_theta;

    *rotated_out_target_x = t_xr + start_x;
    *rotated_out_target_y = t_yr + start_y;

    xil_printf("Rotation (deg): ");
    print_double("", rotation * 180.0 / M_PI);
    xil_printf("\r\n");

    // --------------------------------------------
    // 2️⃣ Open input CSV
    // --------------------------------------------
    res = f_open(&in_file, input_csv, FA_READ);
    if (res != FR_OK) {
        xil_printf("❌ Cannot open input CSV (%d)\r\n", res);
        return -1;
    }

    // Skip header
    f_gets(line, sizeof(line), &in_file);

    // --------------------------------------------
    // 3️⃣ Open output CSV
    // --------------------------------------------
    res = f_open(&out_csv, output_csv,
                 FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) {
        xil_printf("❌ Cannot create rotated CSV (%d)\r\n", res);
        f_close(&in_file);
        return -1;
    }

    f_printf(&out_csv,
             "geom_id,geom_type,vertex_id,x,y\r\n");

    uint32_t total_rows = 0;

    // --------------------------------------------
    // 4️⃣ Stream process CSV only
    // --------------------------------------------
    while (f_gets(line, sizeof(line), &in_file)) {

        uint32_t geom_id;
        uint32_t geom_type;
        uint32_t vertex_id;
        double x, y;

        char *token;

        token = strtok(line, ",");
        if (!token) continue;
        geom_id = (uint32_t)strtoul(token, NULL, 10);

        token = strtok(NULL, ",");
        if (!token) continue;
        geom_type = (uint32_t)strtoul(token, NULL, 10);

        token = strtok(NULL, ",");
        if (!token) continue;
        vertex_id = (uint32_t)strtoul(token, NULL, 10);

        token = strtok(NULL, ",");
        if (!token) continue;
        x = strtod(token, NULL);

        token = strtok(NULL, ",");
        if (!token) continue;
        y = strtod(token, NULL);

        // ----------------------------------
        // Rotate point
        // ----------------------------------
        double xt = x - start_x;
        double yt = y - start_y;

        double xr = xt * cos_theta - yt * sin_theta;
        double yr = xt * sin_theta + yt * cos_theta;

        double x_final = xr + start_x;
        double y_final = yr + start_y;

        // Write rotated CSV
        f_printf(&out_csv,
                 "%u,%u,%u,%.12lf,%.12lf\r\n",
                 geom_id,
                 geom_type,
                 vertex_id,
                 x_final,
                 y_final);

        total_rows++;
    }

    f_close(&in_file);
    f_close(&out_csv);

    // --------------------------------------------
    // 5️⃣ Write Metadata
    // --------------------------------------------
    res = f_open(&meta, metadata_file,
                 FA_CREATE_ALWAYS | FA_WRITE);

    if (res == FR_OK) {

        f_printf(&meta, "[ORIGINAL]\r\n");
        f_printf(&meta, "start_x=%.12lf\r\n", start_x);
        f_printf(&meta, "start_y=%.12lf\r\n", start_y);
        f_printf(&meta, "target_x=%.12lf\r\n", target_x);
        f_printf(&meta, "target_y=%.12lf\r\n\r\n", target_y);

        f_printf(&meta, "[ROTATION]\r\n");
        f_printf(&meta, "angle_rad=%.12lf\r\n", rotation);
        f_printf(&meta, "angle_deg=%.12lf\r\n",
                 rotation * 180.0 / M_PI);
        f_printf(&meta, "cos_theta=%.12lf\r\n", cos_theta);
        f_printf(&meta, "sin_theta=%.12lf\r\n\r\n", sin_theta);

        f_printf(&meta, "[ROTATED]\r\n");
        f_printf(&meta, "start_x=%.12lf\r\n", *rotated_out_start_x);
        f_printf(&meta, "start_y=%.12lf\r\n", *rotated_out_start_y);
        f_printf(&meta, "target_x=%.12lf\r\n", *rotated_out_target_x);
        f_printf(&meta, "target_y=%.12lf\r\n", *rotated_out_target_y);

        f_close(&meta);
    }

    xil_printf("✔ Rotation Complete (CSV Only)\r\n");
    xil_printf("✔ Total Rotated Vertices: %u\r\n", total_rows);

    return total_rows;
}


/**
 * Reads rotated obstacle CSV, translates coordinates to a local origin (0,0)
 * plus padding, writes a new CSV, and populates DDR arrays for PL consumption.
 * Metadata is saved in the specific format for Start, Target, Offset, and Local coords.
 */
int TranslateRotatedSpaceToLocalOrigin(
    const char *input_csv,
    const char *output_csv,
    const char *metadata_file,
    PolygonVertex *vertices_ddr, 
    PolygonRange *ranges_ddr,   
    uint32_t *total_vertices,
    uint32_t *total_geometries,
    double rotated_start_x, double rotated_start_y,
    double rotated_target_x, double rotated_target_y,
    double padding,
    double *local_start_x, double *local_start_y,
    double *local_target_x, double *local_target_y
)
{
    FIL in_file, out_csv, meta;
    FRESULT res;
    char line[256];

    xil_printf("\r\n=====================================\r\n");
    xil_printf(" 🔹 Translating To Local Origin (0,0)\r\n");
    xil_printf("=====================================\r\n");

    // ============================================================
    // PASS 1: Find Global Min Coordinates (Offsets)
    // ============================================================
    res = f_open(&in_file, input_csv, FA_READ);
    if (res != FR_OK) {
        xil_printf("❌ Cannot open input CSV: %s\r\n", input_csv);
        return -1;
    }

    double min_x = 1e30;
    double min_y = 1e30;

    f_gets(line, sizeof(line), &in_file); // Skip header

    while (f_gets(line, sizeof(line), &in_file)) {
        char *token = strtok(line, ","); // geom_id
        token = strtok(NULL, ",");       // geom_type
        token = strtok(NULL, ",");       // vertex_id
        token = strtok(NULL, ",");       // x
        if (!token) continue;
        double x = strtod(token, NULL);
        token = strtok(NULL, ",");       // y
        if (!token) continue;
        double y = strtod(token, NULL);

        if (x < min_x) min_x = x;
        if (y < min_y) min_y = y;
    }
    f_close(&in_file);

    // ============================================================
    // Calculate Local Start/Target Coordinates
    // ============================================================
    *local_start_x  = rotated_start_x  - min_x + padding;
    *local_start_y  = rotated_start_y  - min_y + padding;
    *local_target_x = rotated_target_x - min_x + padding;
    *local_target_y = rotated_target_y - min_y + padding;

    // ============================================================
    // PASS 2: Translate, Write Output CSV, Populate DDR
    // ============================================================
    res = f_open(&in_file, input_csv, FA_READ);
    if (res != FR_OK) return -1;
    
    res = f_open(&out_csv, output_csv, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) { f_close(&in_file); return -1; }

    f_gets(line, sizeof(line), &in_file); // Skip header
    f_printf(&out_csv, "geom_id,geom_type,vertex_id,x,y\r\n");

    uint32_t v_idx = 0;
    uint32_t g_count = 0;
    uint32_t last_geom_id = 0xFFFFFFFF;
    uint32_t current_geom_start_v_idx = 0;
    double c_min_x, c_max_x, c_min_y, c_max_y;

    while (f_gets(line, sizeof(line), &in_file)) {
        uint32_t geom_id, geom_type, vertex_id;
        double x, y;

        char *token = strtok(line, ","); if (!token) continue;
        geom_id = (uint32_t)strtoul(token, NULL, 10);
        token = strtok(NULL, ","); if (!token) continue;
        geom_type = (uint32_t)strtoul(token, NULL, 10);
        token = strtok(NULL, ","); if (!token) continue;
        vertex_id = (uint32_t)strtoul(token, NULL, 10);
        token = strtok(NULL, ","); if (!token) continue;
        x = strtod(token, NULL);
        token = strtok(NULL, ","); if (!token) continue;
        y = strtod(token, NULL);

        double x_local = x - min_x + padding;
        double y_local = y - min_y + padding;

        if (geom_id != last_geom_id) {
            if (last_geom_id != 0xFFFFFFFF) {
                ranges_ddr[g_count - 1].vertex_count = v_idx - current_geom_start_v_idx;
                ranges_ddr[g_count - 1].min_x = c_min_x;
                ranges_ddr[g_count - 1].max_x = c_max_x;
                ranges_ddr[g_count - 1].min_y = c_min_y;
                ranges_ddr[g_count - 1].max_y = c_max_y;
            }
            g_count++;
            last_geom_id = geom_id;
            current_geom_start_v_idx = v_idx;
            c_min_x = c_max_x = x_local;
            c_min_y = c_max_y = y_local;
            ranges_ddr[g_count - 1].geom_id = geom_id;
            ranges_ddr[g_count - 1].start_vertex_index = current_geom_start_v_idx;
        }

        if (x_local < c_min_x) c_min_x = x_local;
        if (x_local > c_max_x) c_max_x = x_local;
        if (y_local < c_min_y) c_min_y = y_local;
        if (y_local > c_max_y) c_max_y = y_local;

        if (v_idx < MAX_VERTICES) {
            vertices_ddr[v_idx].geom_id = geom_id;
            vertices_ddr[v_idx].geom_type = (uint8_t)geom_type;
            vertices_ddr[v_idx].vertex_id = vertex_id;
            vertices_ddr[v_idx].x = x_local;
            vertices_ddr[v_idx].y = y_local;
        }
        v_idx++;
        f_printf(&out_csv, "%u,%u,%u,%.12lf,%.12lf\r\n", geom_id, geom_type, vertex_id, x_local, y_local);
    }

    if (g_count > 0) {
        ranges_ddr[g_count - 1].vertex_count = v_idx - current_geom_start_v_idx;
        ranges_ddr[g_count - 1].min_x = c_min_x;
        ranges_ddr[g_count - 1].max_x = c_max_x;
        ranges_ddr[g_count - 1].min_y = c_min_y;
        ranges_ddr[g_count - 1].max_y = c_max_y;
    }

    f_close(&in_file);
    f_close(&out_csv);

    // ============================================================
    // Write Final Metadata in Requested Format
    // ============================================================
    res = f_open(&meta, metadata_file, FA_CREATE_ALWAYS | FA_WRITE);
    if (res == FR_OK) {
        // Rotated Global Input
        f_printf(&meta, "[ROTATED_INPUT]\r\n");
        f_printf(&meta, "start_x=%.12lf\r\n",  rotated_start_x);
        f_printf(&meta, "start_y=%.12lf\r\n",  rotated_start_y);
        f_printf(&meta, "target_x=%.12lf\r\n", rotated_target_x);
        f_printf(&meta, "target_y=%.12lf\r\n\r\n", rotated_target_y);

        // Translation Offsets
        f_printf(&meta, "[TRANSLATION]\r\n");
        f_printf(&meta, "offset_x=%.12lf\r\n", min_x);
        f_printf(&meta, "offset_y=%.12lf\r\n", min_y);
        f_printf(&meta, "padding=%.12lf\r\n\r\n", padding);

        // Localized Output
        f_printf(&meta, "[LOCAL]\r\n");
        f_printf(&meta, "start_x=%.12lf\r\n",  *local_start_x);
        f_printf(&meta, "start_y=%.12lf\r\n",  *local_start_y);
        f_printf(&meta, "target_x=%.12lf\r\n", *local_target_x);
        f_printf(&meta, "target_y=%.12lf\r\n\r\n", *local_target_y);

        // Summary
        f_printf(&meta, "[SUMMARY]\r\n");
        f_printf(&meta, "total_geometries=%u\r\n", g_count);
        f_close(&meta);
    }

    *total_vertices = v_idx;
    *total_geometries = g_count;
    xil_printf("✔ Metadata Saved. Total Geometries: %u\r\n", g_count);
    return (int)g_count;
}

void save_obstacle_metadata(
    const char *filename,
    uint32_t num_geometries,
    uint32_t total_vertices,
    uint32_t file_size,
    uint32_t crc_value
)
{
    FIL metafile;
    FRESULT res;

    res = f_open(&metafile, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) {
        xil_printf("❌ Failed to create MET file (%d)\r\n", res);
        return;
    }

    // ------------------------------
    // WRITE STRUCTURED METADATA
    // ------------------------------
    f_printf(&metafile, "=== OBSTACLE METADATA ===\n");
    f_printf(&metafile, "File: OBS.BIN\n");
    f_printf(&metafile, "Total Geometries: %u\n", num_geometries);
    f_printf(&metafile, "Total Vertices: %u\n", total_vertices);
    f_printf(&metafile, "File Size (bytes): %u\n", file_size);
    f_printf(&metafile, "CRC32: 0x%08X\n", crc_value);
    f_printf(&metafile, "--------------------------\n");

    f_close(&metafile);

    xil_printf("✅ Metadata saved to %s\r\n", filename);
}