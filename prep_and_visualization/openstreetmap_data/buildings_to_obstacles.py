#!/usr/bin/env python3
# ==========================================================================
#  File: buildings_to_obstacles.py
#  Author: Sitenda Amos, College of Computer Science,
#          Shandong University of Science and Technology – Qingdao, China
#
#  Description:
#      Converts OpenStreetMap (OSM) building footprints into FPGA-friendly
#      circular obstacles for UAV path planning experiments.
#
#      Processing stages:
#          1) Load building footprints from disk (GeoPackage)
#          2) Approximate buildings as equivalent-area circles
#          3) Select the largest obstacles (hardware constraint)
#          4) Normalize obstacle coordinates into bounded FPGA search space
#
# ==========================================================================

import geopandas as gpd
import numpy as np
import math

# ==========================================================================
# Global Configuration (single source of truth)
# ==========================================================================

# Input
# BUILDINGS_FILE = "qingdao_buildings.gpkg"
BUILDINGS_FILE = "new_huangdao_buildings.gpkg"
QINGDAO_BUILDINGS_FILE = "qingdao_buildings.gpkg"
KEJI_BUILDINGS_FILE = "keji_buildings.gpkg"
BUILDINGS_LAYER = "buildings"

# Hardware limits
MAX_OBSTACLES = 19003    # from 32
MIN_RADIUS = 2.0     # meters
MAX_RADIUS = 50.0    # meters

# FPGA-friendly normalization bounds
XY_MIN, XY_MAX = -100.0, 100.0
R_MIN, R_MAX   = 1.0, 10.0

# Output files
CSV_OUTPUT_FILE = "qingdao_uav_obstacles_normalized.csv"
KEJI_CSV_OUTPUT_FILE = "keji_uav_obstacles_normalized.csv"
HEADER_OUTPUT_FILE = "qingdao_uav_obstacles_normalized.h"

# ==========================================================================
# Utility Functions
# ==========================================================================

def normalize(val, vmin, vmax, new_min, new_max):
    """Linear normalization with safety check."""
    if vmax == vmin:
        return new_min
    return new_min + (val - vmin) * (new_max - new_min) / (vmax - vmin)


# ==========================================================================
# Core Processing Functions
# ==========================================================================

def load_buildings(filepath, layer):
    """Load building footprints from GeoPackage."""
    gdf = gpd.read_file(filepath, layer=layer)
    print(f"Buildings loaded: {len(gdf)}")
    return gdf


def buildings_to_circular_obstacles(gdf, max_obs=MAX_OBSTACLES):
    """
    Convert building polygons into circular obstacles (x, y, r).

    Parameters
    ----------
    gdf : GeoDataFrame
        Building footprints in projected CRS (meters)
    max_obs : int
        Maximum number of obstacles (hardware limit)

    Returns
    -------
    np.ndarray of shape (N, 3)
        Circular obstacles [x, y, radius]
    """

    obstacle_list = []

    for geom in gdf.geometry:
        if geom is None or geom.is_empty:
            continue

        c = geom.centroid
        x, y = c.x, c.y

        area = geom.area
        r = math.sqrt(area / math.pi)

        if r < MIN_RADIUS or r > MAX_RADIUS:
            continue

        obstacle_list.append((x, y, r))

    # Sort by radius (largest first)
    obstacle_list.sort(key=lambda o: o[2], reverse=True)

    # Limit to hardware maximum
    obstacle_list = obstacle_list[:max_obs]

    return np.array(obstacle_list, dtype=np.float32)


def normalize_obstacles(obstacles):
    """
    Normalize obstacles into FPGA-friendly bounds.

    Output:
        x,y ∈ [XY_MIN, XY_MAX]
        r   ∈ [R_MIN, R_MAX]
    """
    xs, ys, rs = obstacles[:, 0], obstacles[:, 1], obstacles[:, 2]

    xmin, xmax = xs.min(), xs.max()
    ymin, ymax = ys.min(), ys.max()
    max_extent = max(xmax - xmin, ymax - ymin)

    normalized = []

    for x, y, r in obstacles:
        xn = normalize(x, xmin, xmax, XY_MIN, XY_MAX)
        yn = normalize(y, ymin, ymax, XY_MIN, XY_MAX)
        rn = normalize(r, 0.0, max_extent, R_MIN, R_MAX)

        normalized.append((xn, yn, rn))

    return np.array(normalized, dtype=np.float32)

def save_obstacles_csv(obstacles, filepath):
    """
    Save normalized obstacles to CSV.

    Format:
        x, y, r
    """
    header = "x,y,r"
    np.savetxt(
        filepath,
        obstacles,
        delimiter=",",
        header=header,
        comments="",
        fmt="%.6f"
    )
    print(f"✔ Obstacles saved to CSV: {filepath}")


def save_obstacles_header(obstacles, filepath):
    """
    Save obstacles as a C header for FPGA integration.
    """
    n = obstacles.shape[0]

    with open(filepath, "w") as f:
        f.write("// ==================================================\n")
        f.write("// Auto-generated UAV obstacle map\n")
        f.write("// Source: OpenStreetMap (OSM)\n")
        f.write("// Format: [x, y, r]\n")
        f.write("// ==================================================\n\n")

        f.write("#ifndef UAV_OBSTACLES_NORMALIZED_H\n")
        f.write("#define UAV_OBSTACLES_NORMALIZED_H\n\n")

        f.write(f"#define UAV_NUM_OBSTACLES {n}\n\n")

        f.write("static const float UAV_OBSTACLES[UAV_NUM_OBSTACLES * 3] = {\n")

        for i, (x, y, r) in enumerate(obstacles):
            f.write(f"    {x:.6f}f, {y:.6f}f, {r:.6f}f")
            if i != n - 1:
                f.write(",")
            f.write("\n")

        f.write("};\n\n")
        f.write("#endif // UAV_OBSTACLES_NORMALIZED_H\n")

    print(f"✔ Obstacles saved to FPGA header: {filepath}")



# ==========================================================================
# Entry Point
# ==========================================================================

def main():
    # 1️⃣ Load buildings
    gdf = load_buildings(KEJI_BUILDINGS_FILE, BUILDINGS_LAYER)

    # 2️⃣ Convert to circular obstacles
    obstacles = buildings_to_circular_obstacles(gdf, MAX_OBSTACLES)
    print(f"Obstacles selected: {len(obstacles)}")
    print("Sample (meters):")
    print(obstacles[:5])

    # 3️⃣ Normalize for FPGA
    obstacles_norm = normalize_obstacles(obstacles)
    print("\nNormalized obstacles [x, y, r]:")
    print(obstacles_norm[:5])

    # 4️⃣ Export
    save_obstacles_csv(obstacles_norm, KEJI_CSV_OUTPUT_FILE)
    save_obstacles_header(obstacles_norm, HEADER_OUTPUT_FILE)

if __name__ == "__main__":
    main()
