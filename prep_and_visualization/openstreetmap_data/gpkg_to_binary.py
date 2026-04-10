# gpkg_to_binary.py

import struct
import geopandas as gpd
import os

import numpy as np
from matplotlib import pyplot as plt
from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union


# ================================================================
# 🔎 Utility: Count Geometry Stats
# ================================================================

def compute_geometry_stats(gdf):

    poly_count = 0
    line_count = 0
    point_count = 0
    total_vertices = 0

    for geom in gdf.geometry:

        if isinstance(geom, Polygon):
            poly_count += 1
            total_vertices += len(geom.exterior.coords)

        elif isinstance(geom, LineString):
            line_count += 1
            total_vertices += len(geom.coords)

        elif isinstance(geom, Point):
            point_count += 1
            total_vertices += 1

    return {
        "polygons": poly_count,
        "linestrings": line_count,
        "points": point_count,
        "total_vertices": total_vertices
    }


def fuse_close_convex_hulls(gdf, min_distance=8.0, max_v=16):
    """
    Iteratively joins convex hulls that are within min_distance or overlapping
    until no more merges are possible. This prevents interlocking hulls.
    """
    if gdf.empty:
        return gdf

    current_gdf = gdf.copy()
    has_changed = True
    iteration = 0

    while has_changed:
        prev_count = len(current_gdf)

        # 1. Expand to find neighbors (overlapping expansion = interlocking/close)
        expansion = min_distance / 2.0
        # Use join_style=3 (BEVEL) to keep vertex counts low
        expanded = current_gdf.buffer(expansion, join_style=3)

        # 2. Merge all overlapping shapes into unified components
        merged = unary_union(expanded)

        if hasattr(merged, "geoms"):
            merged_geoms = list(merged.geoms)
        else:
            merged_geoms = [merged]

        # 3. Create new Convex Hulls from these merged components
        fused_geoms = []
        for geom in merged_geoms:
            # We take the convex hull of the merged group to fill the "gap"
            # that was causing the interlocking issue.
            fused_hull = geom.convex_hull

            # 4. Shrink back down to original intended size
            shrunken_hull = fused_hull.buffer(-expansion, join_style=3)

            # Final safety convex_hull to ensure FPGA-compatible simplicity
            final_hull = shrunken_hull.convex_hull

            if not final_hull.is_empty:
                fused_geoms.append(final_hull)

        current_gdf = gpd.GeoDataFrame(geometry=fused_geoms, crs=gdf.crs)

        # Check if the number of obstacles decreased
        if len(current_gdf) == prev_count:
            has_changed = False

        iteration += 1
        print(f"Merge iteration {iteration}: {prev_count} -> {len(current_gdf)} obstacles")

    # 5. Final vertex constraint enforcement
    return ensure_convex_max_vertices(current_gdf, max_v=max_v)

def ensure_convex_max_vertices(gdf, max_v=16):
    """
    Converts polygons to convex hulls and ensures they have no more than max_v vertices.
    """
    processed_geoms = []

    for geom in gdf.geometry:
        if not isinstance(geom, Polygon):
            processed_geoms.append(geom)
            continue

        # 1. Convert to Convex Hull (Eliminates the 'outside line' problem)
        convex_geom = geom.convex_hull

        # 2. Check vertex count
        # exterior.coords includes the closing vertex (so 16 vertices is 17 coords)
        coords = list(convex_geom.exterior.coords)

        if len(coords) - 1 > max_v:
            # Iteratively simplify until vertex count is under the limit
            tol = 0.1
            simplified = convex_geom
            while len(list(simplified.exterior.coords)) - 1 > max_v:
                simplified = convex_geom.simplify(tol, preserve_topology=True)
                tol += 0.2  # Increase 'melting' strength
            processed_geoms.append(simplified)
        else:
            processed_geoms.append(convex_geom)

    return gpd.GeoDataFrame(geometry=processed_geoms, crs=gdf.crs)



# ================================================================
# 🧼 Advanced Cleaning
# ================================================================

def clean_obstacles_advanced(
        gdf_input,
        min_distance=8.0,
        simplify_tol=1.5,
        remove_holes=True):

    if gdf_input.empty:
        return gdf_input

    gdf = gdf_input.copy()

    # Remove contained polygons
    to_keep = []

    for i, geom_i in enumerate(gdf.geometry):
        contained = False
        for j, geom_j in enumerate(gdf.geometry):
            if i != j and geom_i.within(geom_j):
                contained = True
                break
        if not contained:
            to_keep.append(geom_i)

    gdf = gpd.GeoDataFrame(geometry=to_keep, crs=gdf.crs)

    # Remove interior holes
    if remove_holes:
        cleaned = []
        for geom in gdf.geometry:
            if isinstance(geom, Polygon):
                cleaned.append(Polygon(geom.exterior))
            else:
                cleaned.append(geom)
        gdf = gpd.GeoDataFrame(geometry=cleaned, crs=gdf.crs)

    # Merge close obstacles
    expansion = (min_distance / 2.0)
    expanded = gdf.buffer(expansion)
    merged = unary_union(expanded)

    if hasattr(merged, "geoms"):
        merged_geoms = list(merged.geoms)
    else:
        merged_geoms = [merged]

    final_geoms = [geom.buffer(-expansion) for geom in merged_geoms]

    gdf = gpd.GeoDataFrame(geometry=final_geoms, crs=gdf.crs)

    # Simplify geometry
    gdf["geometry"] = gdf["geometry"].simplify(
        tolerance=simplify_tol,
        preserve_topology=True
    )

    # Remove duplicate vertices
    def remove_duplicate_vertices(poly):
        coords = list(poly.exterior.coords)
        unique = []
        for c in coords:
            if len(unique) == 0 or c != unique[-1]:
                unique.append(c)
        return Polygon(unique)

    final = []

    for geom in gdf.geometry:
        if isinstance(geom, Polygon):
            final.append(remove_duplicate_vertices(geom))
        else:
            final.append(geom)

    gdf_final = gpd.GeoDataFrame(geometry=final, crs=gdf.crs)

    return gdf_final


def remove_rounded_corners(gdf, min_dist=5.0):
    """
    Iterates through each polygon and removes points that are closer than min_dist
    to the 'current' reference point, effectively collapsing rounded corners.
    """
    processed_geoms = []

    for geom in gdf.geometry:
        if not isinstance(geom, Polygon):
            processed_geoms.append(geom)
            continue

        # Get the exterior coordinates (last point is a duplicate of the first)
        coords = list(geom.exterior.coords)
        if len(coords) < 4:  # Cannot decimate a triangle further
            processed_geoms.append(geom)
            continue

        # Start with the first point
        new_coords = [coords[0]]
        current_idx = 0

        # Walk along the polygon
        i = 1
        while i < len(coords):
            p1 = np.array(coords[current_idx])
            p2 = np.array(coords[i])

            # Calculate Euclidean distance between the last kept point and candidate
            dist = np.linalg.norm(p1 - p2)

            if dist >= min_dist:
                # This point is far enough away, keep it and make it the new reference
                new_coords.append(coords[i])
                current_idx = i

            i += 1

        # Ensure the polygon is still closed and valid
        if len(new_coords) > 2:
            if new_coords[-1] != new_coords[0]:
                new_coords.append(new_coords[0])
            processed_geoms.append(Polygon(new_coords))
        else:
            # Fallback: if decimation destroyed the shape, keep original
            processed_geoms.append(geom)

    return gpd.GeoDataFrame(geometry=processed_geoms, crs=gdf.crs)


# ================================================================
# 📦 Binary Writer + Summary
# ================================================================

def gdf_to_binary(gdf, output_bin):

    total_geometries = 0
    total_vertices = 0

    with open(output_bin, "wb") as f:

        for geom in gdf.geometry:

            if isinstance(geom, Polygon):
                geom_type = 0
                coords = list(geom.exterior.coords)

            elif isinstance(geom, LineString):
                geom_type = 1
                coords = list(geom.coords)

            elif isinstance(geom, Point):
                geom_type = 2
                coords = [(geom.x, geom.y)]

            else:
                continue

            vertex_count = len(coords)

            f.write(struct.pack("B", geom_type))
            f.write(struct.pack("H", vertex_count))

            for x, y in coords:
                f.write(struct.pack("dd", float(x), float(y)))

            total_geometries += 1
            total_vertices += vertex_count

    file_size = os.path.getsize(output_bin)

    return {
        "total_geometries": total_geometries,
        "total_vertices": total_vertices,
        "file_size_bytes": file_size
    }

# ================================================================
# 📄 CSV Writer Version
# ================================================================

def gdf_to_csv(gdf, output_csv):

    total_geometries = 0
    total_vertices = 0

    with open(output_csv, "w") as f:

        # Write header
        f.write("geom_id,geom_type,vertex_id,x,y\n")

        geom_id = 0

        for geom in gdf.geometry:

            if isinstance(geom, Polygon):
                geom_type = 0
                coords = list(geom.exterior.coords)

            elif isinstance(geom, LineString):
                geom_type = 1
                coords = list(geom.coords)

            elif isinstance(geom, Point):
                geom_type = 2
                coords = [(geom.x, geom.y)]

            else:
                continue

            for vertex_id, (x, y) in enumerate(coords):

                f.write(f"{geom_id},{geom_type},{vertex_id},{float(x)},{float(y)}\n")
                total_vertices += 1

            total_geometries += 1
            geom_id += 1

    file_size = os.path.getsize(output_csv)

    return {
        "total_geometries": total_geometries,
        "total_vertices": total_vertices,
        "file_size_bytes": file_size
    }


def visualize_preprocessing(gdf_original, gdf_cleaned):
    """
    Overlays the simplified convex hulls on top of the original geometries.
    """
    fig, ax = plt.subplots(figsize=(12, 10))

    # 1. Plot Original Geometries (Red Outline)
    gdf_original.plot(ax=ax, facecolor='none', edgecolor='red',
                      linewidth=1, label='Original Obstacles', alpha=0.7)

    # 2. Plot Cleaned Convex Hulls (Blue Semi-Transparent)
    # We use a distinct color to see how the 'caves' are filled
    gdf_cleaned.plot(ax=ax, facecolor='blue', edgecolor='darkblue',
                     linewidth=1.5, alpha=0.3, label='HLS Search Space (Convex)')

    # 3. Aesthetics
    ax.set_title("Obstacle Verification: Original vs. FPGA Search Space")
    ax.set_xlabel("X (m)")
    ax.set_ylabel("Y (m)")

    # Simple trick for legend with geopandas
    from matplotlib.lines import Line2D
    custom_lines = [Line2D([0], [0], color='red', lw=1),
                    Line2D([0], [0], color='blue', lw=4, alpha=0.3)]
    ax.legend(custom_lines, ['Original Indented Obstacles', 'Simplified Convex Hulls'])

    plt.grid(True, linestyle='--', alpha=0.6)
    plt.show()


# ================================================================
# 📝 Logging Function
# ================================================================

def log_preprocessing_info(log_path,
                           original_stats,
                           cleaned_stats,
                           binary_stats):

    with open(log_path, "w") as log:

        log.write("=================================================\n")
        log.write(" OBSTACLE PREPROCESSING REPORT\n")
        log.write("=================================================\n\n")

        log.write("---- ORIGINAL GPKG STATS ----\n")
        for k, v in original_stats.items():
            log.write(f"{k}: {v}\n")

        log.write("\n---- CLEANED GEOMETRY STATS ----\n")
        for k, v in cleaned_stats.items():
            log.write(f"{k}: {v}\n")

        log.write("\n---- BINARY FILE STATS ----\n")
        for k, v in binary_stats.items():
            log.write(f"{k}: {v}\n")

        log.write("\nBinary Layout:\n")
        log.write("geometry_type (uint8)\n")
        log.write("vertex_count (uint16)\n")
        log.write("vertex_x (float32)\n")
        log.write("vertex_y (float32)\n")

        log.write("\n=================================================\n")

    print(f"✔ Log written to: {log_path}")


import geopandas as gpd
import matplotlib.pyplot as plt

def visualize_keji_obstacles(gpkg_path="all_keji_obstacles.gpkg"):
    """
    Semantic visualization:
    - Water → Blue
    - Vegetation → Green
    - Buildings → Gray
    - Others → Light brown
    """

    gdf = gpd.read_file(gpkg_path)

    fig, ax = plt.subplots(figsize=(12, 10))

    # Default color
    gdf["color"] = "#d9d9d9"

    # 🔍 Try to detect common OSM-like fields
    for col in gdf.columns:
        print("Column:", col)

    # --------------------------------------------------
    # Adjust these based on your attribute names
    # --------------------------------------------------
    if "landuse" in gdf.columns:
        gdf.loc[gdf["landuse"].str.contains("forest|grass|meadow", case=False, na=False), "color"] = "#4CAF50"

    if "natural" in gdf.columns:
        gdf.loc[gdf["natural"].str.contains("water|lake|river", case=False, na=False), "color"] = "#2196F3"
        gdf.loc[gdf["natural"].str.contains("wood|tree", case=False, na=False), "color"] = "#2E7D32"

    if "building" in gdf.columns:
        gdf.loc[gdf["building"].notna(), "color"] = "#616161"

    if "amenity" in gdf.columns:
        gdf.loc[gdf["amenity"].str.contains("school|university", case=False, na=False), "color"] = "#9E9E9E"

    # --------------------------------------------------
    # Plot
    # --------------------------------------------------
    gdf.plot(
        ax=ax,
        color=gdf["color"],
        edgecolor="black",
        linewidth=0.5,
        alpha=0.9
    )

    # Title
    ax.set_title(
        "Shandong University of Science and Technology - Qingdao Campus",
        fontsize=16,
        fontweight="bold"
    )

    ax.set_xlabel("X Coordinate (m)")
    ax.set_ylabel("Y Coordinate (m)")

    ax.set_aspect('equal')
    ax.grid(True, linestyle='--', alpha=0.4)

    plt.tight_layout()
    plt.show()

# ================================================================
# 🚀 MAIN (FIXED)
# ================================================================

def main():
    os.makedirs("output", exist_ok=True)

    input_gpkg = "all_keji_obstacles.gpkg"
    output_bin = "OBS.BIN"
    output_csv = "OBS.CSV"
    log_file = "output/obstacles_preprocessing_info.log"

    visualize_keji_obstacles()

    # gdf_original = gpd.read_file(input_gpkg)
    # original_stats = compute_geometry_stats(gdf_original)
    #
    # # ---- CLEANING ----
    # # Step 1: Standard cleaning
    # gdf_cleaned = clean_obstacles_advanced(
    #     gdf_original,
    #     min_distance=8.0,
    #     simplify_tol=1.0,
    #     remove_holes=True
    # )
    #
    # # Step 2: Convert to convex hulls initially
    # print("Initial convex hull conversion...")
    # gdf_cleaned = ensure_convex_max_vertices(gdf_cleaned, max_v=16)
    #
    # # Step 3: Join hulls that are now too close or overlapping
    # print(f"Fusing hulls within 8.0m distance...")
    # gdf_cleaned = fuse_close_convex_hulls(gdf_cleaned, min_distance=8.0, max_v=16)
    #
    # # Step 4: Remove rounded corners (Point Decimation)
    # print("Decimating rounded corners (5m threshold)...")
    # gdf_cleaned = remove_rounded_corners(gdf_cleaned, min_dist=5.0)
    #
    # cleaned_stats = compute_geometry_stats(gdf_cleaned)
    #
    # # ---- EXPORTS (FIXED NAMES) ----
    # # 1. Save the actual BINARY file for the FPGA/MPSoC
    # binary_stats = gdf_to_binary(gdf_cleaned, output_bin)
    #
    # # 2. Save a CSV version for manual verification on PC
    # csv_stats = gdf_to_csv(gdf_cleaned, output_csv)
    #
    # # ---- LOGGING ----
    # log_preprocessing_info(log_file, original_stats, cleaned_stats, binary_stats)
    #
    # print(f"✔ Preprocessing complete. Binary: {output_bin}, CSV: {output_csv}")
    # visualize_preprocessing(gdf_original, gdf_cleaned)

if __name__ == "__main__":
    main()
