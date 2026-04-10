import os
import random

import geopandas as gpd
import pandas as pd
from matplotlib import pyplot as plt
from shapely import box
from shapely.geometry import Point, LineString

from clean_and_merge import clean_and_merge_obstacles_from_file
from find_boundary_points import PADDING_AT_BOUNDARY
from generate_constraints import generate_waypoint_constraints, sharpen_obstacle_corners, enforce_full_reachability, \
    compute_row_slices
from rotate_mission_space import translate_to_local_origin, rotate_mission_space

POINTS_PER_DIM = 60   # or pass as argument


def map_obstacles_to_dimensions(gdf_obs, df_meta):
    """
    Creates a dictionary mapping dimension_ids to the union of
    obstacles overlapping that dimension's X-range.
    """
    obs_dim_map = {}

    # Get the global Y bounds once to create full-height slices
    min_y, max_y = gdf_obs.total_bounds[1], gdf_obs.total_bounds[3]

    for _, dim in df_meta.iterrows():
        d_id = int(dim['dimension_id'])
        min_x, max_x = dim['x_start'], dim['x_end']

        # Create a rectangular 'slice' for this dimension
        search_area = box(min_x, min_y, max_x, max_y)

        # Spatial query: find obstacles that intersect this specific slice
        # Using sindex (spatial index) for a massive speed boost
        possible_matches_index = gdf_obs.sindex.query(search_area, predicate="intersects")
        intersecting_obs = gdf_obs.iloc[possible_matches_index]

        # Union the intersecting geometries for easy intersection checks later
        if not intersecting_obs.empty:
            obs_dim_map[d_id] = intersecting_obs.geometry.union_all()
        else:
            # Handle empty dimensions (rare, but good for safety)
            obs_dim_map[d_id] = None

    return obs_dim_map

def generate_single_kernel_individual(points_by_dim, dims, target_p, start_node=None):
    """
    Individual generator using 192-bit structured connectivity.
    Randomized jump selection across all valid forward connections.
    """

    import random

    # ---------------------------------------------------------
    # 1️⃣ Initialize Start
    # ---------------------------------------------------------

    current_pt = start_node if start_node else random.choice(points_by_dim[dims[0]])

    path_coords = [(current_pt['x_0'], current_pt['y_0'])]
    genes = [int(current_pt['local_id'])]
    dimensions_visited = [int(current_pt['dimension_id'])]

    visited_coords = set(path_coords)

    # ---------------------------------------------------------
    # 2️⃣ Traverse
    # ---------------------------------------------------------

    for _ in range(len(dims) * 3):

        d_curr = int(current_pt['dimension_id'])

        # Terminal condition
        if d_curr == dims[-1]:
            path_coords.append(target_p)
            return path_coords, genes, dimensions_visited

        conn_str = current_pt['connectivity_192bit']

        candidate_moves = []

        # -----------------------------------------------------
        # Decode ALL 6 forward blocks
        # -----------------------------------------------------

        for block in range(6):

            block_start = block * 32
            block_bits = conn_str[block_start:block_start + 32]

            local_ids = [
                int(block_bits[i:i+8], 2)
                for i in range(0, 32, 8)
            ]

            step = 6 - block
            target_d = d_curr + step

            if target_d not in points_by_dim:
                continue

            target_pts = points_by_dim[target_d]

            for lid in local_ids:

                if lid == 127:
                    continue

                if lid >= len(target_pts):
                    continue

                next_pt = target_pts[lid]
                coord = (next_pt['x_0'], next_pt['y_0'])

                if coord not in visited_coords:
                    candidate_moves.append(next_pt)

        # -----------------------------------------------------
        # If no move possible
        # -----------------------------------------------------

        if not candidate_moves:
            return None, None, None

        # -----------------------------------------------------
        # RANDOM CHOICE ACROSS ALL DIMENSIONS
        # -----------------------------------------------------

        next_pt = random.choice(candidate_moves)

        # -----------------------------------------------------
        # Update state
        # -----------------------------------------------------

        current_pt = next_pt

        path_coords.append((current_pt['x_0'], current_pt['y_0']))
        genes.append(int(current_pt['local_id']))
        dimensions_visited.append(int(current_pt['dimension_id']))

        visited_coords.add((current_pt['x_0'], current_pt['y_0']))

    return None, None, None



def build_192bit_connectivity(
        df_pts,
        forbidden_zone,
        D_MAX,
        target_final
):
    """
    Creates 192-bit connectivity string per waypoint.
    """

    from shapely.geometry import Point, LineString
    import math

    # Group by dimension
    dim_grouped = {
        d: df_pts[df_pts['dimension_id'] == d].to_dict('records')
        for d in range(D_MAX)
    }

    connectivity_records = []

    for d in range(D_MAX):

        current_points = dim_grouped[d]

        for p in current_points:

            p_geom = Point(p['x_0'], p['y_0'])
            connectivity_slots = []

            # -------------------------------------------------
            # Look ahead 6 dimensions
            # -------------------------------------------------

            for jump in range(6, 0, -1):  # i+6 down to i+1

                next_dim = d + jump

                selected_ids = []

                if next_dim >= D_MAX:
                    selected_ids = []
                else:

                    next_points = dim_grouped[next_dim]

                    # -------------------------------------------------
                    # Standard rule for i+6 to i+2
                    # -------------------------------------------------
                    if jump >= 2:

                        for n in sorted(next_points, key=lambda x: x["local_id"]):

                            n_geom = Point(n['x_0'], n['y_0'])

                            if not LineString([p_geom, n_geom]).intersects(forbidden_zone):
                                selected_ids.append(n["local_id"])

                            if len(selected_ids) == 4:
                                break

                    # -------------------------------------------------
                    # Special rule for i+1
                    # -------------------------------------------------
                    else:

                        connected_points = []

                        for n in next_points:
                            n_geom = Point(n['x_0'], n['y_0'])
                            if not LineString([p_geom, n_geom]).intersects(forbidden_zone):
                                connected_points.append(n)

                        if p["forward_connectivity"] <= 4:
                            selected_ids = [n["local_id"] for n in connected_points][:4]

                        else:
                            # Prefer row proximity
                            row = p["row_id"]

                            def row_priority(n):
                                return abs(n["row_id"] - row)

                            # Filter connectable first
                            connected_points.sort(
                                key=lambda n: (
                                    row_priority(n),
                                    math.dist(
                                        (p['x_0'], p['y_0']),
                                        (n['x_0'], n['y_0'])
                                    )
                                )
                            )

                            selected_ids = [n["local_id"] for n in connected_points[:4]]

                # Pad with 127
                while len(selected_ids) < 4:
                    selected_ids.append(127)

                connectivity_slots.extend(selected_ids)

            # Convert to 192-bit binary string
            binary_string = ''.join(
                format(val, '08b') for val in connectivity_slots
            )

            p["connectivity_192bit"] = binary_string
            connectivity_records.append(p)

    return pd.DataFrame(connectivity_records)


def generate_kernel_connectivity(df_pts, df_meta, forbidden_zone):
    """
    Generates a 39-bit connectivity string per point with strict priority ordering:

        i+7
        i+6
        i+5
        i+4
        i+3
        i+2
        i+1     (5 bits each = 35)
        i       (4 bits)

    Total = 39 bits
    """

    D_count = int(df_meta['dimension_id'].max() + 1)

    # Sort by Y for stable local_id logic
    points_by_dim = {
        d: df_pts[df_pts['dimension_id'] == d]
            .sort_values('y_0')
            .to_dict('records')
        for d in range(D_count)
    }

    final_records = []

    for d in range(D_count):
        curr_pts = points_by_dim[d]
        count_in_this_dim = len(curr_pts)

        for p_idx, p_curr_dict in enumerate(curr_pts):

            p_curr_geom = Point(p_curr_dict['x_0'], p_curr_dict['y_0'])
            connectivity_bits = []

            # ---------------------------------------------------
            # Forward Dimensions: i+7 → i+1
            # ---------------------------------------------------

            for step in range(7, 0, -1):  # 7,6,5,4,3,2,1

                target_d = d + step
                bits_for_dim = []

                if target_d < D_count:

                    target_pts = points_by_dim[target_d]

                    # Randomly select up to 5 points
                    sample_pts = random.sample(
                        target_pts,
                        min(5, len(target_pts))
                    )

                    for pt in sample_pts:
                        p_target_geom = Point(pt['x_0'], pt['y_0'])
                        path = LineString([p_curr_geom, p_target_geom])

                        if not path.intersects(forbidden_zone):
                            bits_for_dim.append("1")
                        else:
                            bits_for_dim.append("0")

                    # Pad if fewer than 5
                    while len(bits_for_dim) < 5:
                        bits_for_dim.append("0")

                else:
                    bits_for_dim = ["0"] * 5

                connectivity_bits.extend(bits_for_dim)

            # ---------------------------------------------------
            # Same Dimension (4 forward-only)
            # ---------------------------------------------------

            same_dim_bits = []

            forward_pts = [
                pt for pt in curr_pts
                if pt['x_0'] >= p_curr_dict['x_0']
                and not (
                    pt['x_0'] == p_curr_dict['x_0'] and
                    pt['y_0'] == p_curr_dict['y_0']
                )
            ]

            sample_pts = random.sample(
                forward_pts,
                min(4, len(forward_pts))
            )

            for pt in sample_pts:
                p_target_geom = Point(pt['x_0'], pt['y_0'])
                path = LineString([p_curr_geom, p_target_geom])

                if not path.intersects(forbidden_zone):
                    same_dim_bits.append("1")
                else:
                    same_dim_bits.append("0")

            while len(same_dim_bits) < 4:
                same_dim_bits.append("0")

            connectivity_bits.extend(same_dim_bits)

            # ---------------------------------------------------
            # Final 39-bit string
            # ---------------------------------------------------

            connectivity_string = "".join(connectivity_bits)

            if len(connectivity_string) != 39:
                raise ValueError(
                    f"Connectivity length incorrect: {len(connectivity_string)}"
                )

            p_curr_dict['connectivity_string'] = connectivity_string
            p_curr_dict['local_id'] = p_idx
            p_curr_dict['num_points_per_dim'] = count_in_this_dim

            final_records.append(p_curr_dict)

    return pd.DataFrame(final_records)


def visualize_kernel_connectivity_individuals(df_conn, df_meta, row_slices,
                                              gdf_obstacles, start_p, target_p,
                                              num_individuals=5, output_dir="output"):

    dims = sorted(df_conn['dimension_id'].unique())

    # IMPORTANT: sort by local_id so index matches
    points_by_dim = {
        d: df_conn[df_conn['dimension_id'] == d]
                .sort_values('local_id')
                .to_dict('records')
        for d in dims
    }

    fig, ax = plt.subplots(figsize=(18, 9))
    gdf_obstacles.plot(ax=ax, color='whitesmoke',
                       edgecolor='black', alpha=0.7, zorder=2)

    # Dimension boundaries
    for _, row in df_meta.iterrows():
        ax.axvline(x=row['x_end'], color='cyan',
                   linestyle='--', alpha=0.2, linewidth=0.8)

    # Row boundaries
    for row_info in row_slices:
        ax.axhline(y=row_info["y_min"],
                   color='purple',
                   linestyle='--',
                   linewidth=0.6,
                   alpha=0.2)

    # Plot nodes
    ax.scatter(df_conn['x_0'], df_conn['y_0'],
               c='lightgray', s=5, alpha=0.4, zorder=3)

    # ---------------------------------------------------------
    # Generate Individuals
    # ---------------------------------------------------------

    paths_created, attempts = 0, 0

    while paths_created < num_individuals and attempts < (num_individuals * 100):

        attempts += 1

        coords, genes, dims_visited = generate_single_kernel_individual(
            points_by_dim,
            dims,
            target_p
        )

        if coords:
            paths_created += 1
            px, py = zip(*coords)

            ax.plot(px, py,
                    marker='o',
                    markersize=3,
                    linewidth=2,
                    alpha=0.8,
                    label=f"Indiv {paths_created}")

            print(f"▶ Indiv #{paths_created} | Hops: {len(genes)} | Dims: {dims_visited}")

    ax.scatter(*start_p, color='lime',
               marker='P', s=250, edgecolor='black')

    ax.scatter(*target_p, color='blue',
               marker='X', s=250, edgecolor='black')

    ax.set_title(f"Kernel Search Space: {paths_created} Valid Individuals")
    ax.legend(loc='upper right', bbox_to_anchor=(1.15, 1))
    plt.tight_layout()
    plt.show()


def visualize_search_space_structure(df_conn, df_meta, row_slices,
                                     gdf_obstacles, start_p, target_p,
                                     output_dir="output"):

    forbidden_viz = gdf_obstacles.geometry.buffer(2.0).union_all()

    fig, ax = plt.subplots(figsize=(18, 9))

    gdf_obstacles.plot(ax=ax, color='lightgray', edgecolor='darkgray', alpha=0.6)

    gpd.GeoSeries([forbidden_viz]).boundary.plot(
        ax=ax, color='red', linewidth=0.5, linestyle=':', alpha=0.4
    )

    # Dimension boundaries
    all_x_boundaries = sorted(list(df_meta['x_start']) + [df_meta['x_end'].iloc[-1]])

    for i, x_line in enumerate(all_x_boundaries):
        ax.axvline(x=x_line, color='teal', linestyle='--', linewidth=1, alpha=0.2)
        if i < len(all_x_boundaries) - 1:
            mid_x = (all_x_boundaries[i] + all_x_boundaries[i + 1]) / 2
            ax.text(mid_x, ax.get_ylim()[1], f"D{i}", color='teal',
                    ha='center', va='bottom', fontsize=7, alpha=0.5)

    # -----------------------------------------
    # Row boundaries (horizontal slicing)
    # -----------------------------------------

    for row_info in row_slices:
        y_line = row_info["y_min"]

        ax.axhline(y=y_line,
                   color='purple',
                   linestyle='--',
                   linewidth=0.8,
                   alpha=0.2)

        # Optional row labels
        mid_y = (row_info["y_min"] + row_info["y_max"]) / 2
        ax.text(ax.get_xlim()[0],
                mid_y,
                f"R{row_info['row_id']}",
                color='purple',
                fontsize=6,
                va='center',
                alpha=0.4)


    infill = df_conn[df_conn['is_corner'] == 0]
    ax.scatter(infill['x_0'], infill['y_0'],
               color='blue', s=4, alpha=0.3)

    ax.scatter(*start_p, color='lime', marker='P', s=250, edgecolor='black')
    ax.scatter(*target_p, color='magenta', marker='X', s=250, edgecolor='black')

    ax.set_title(f"Search Space Architecture\nDimensions: {len(df_meta)} | Valid Waypoints: {len(df_conn)}")
    plt.tight_layout()
    plt.show()


start_global = (1.33696e7, 4.3006e6)
target_global = (1.33724e7, 4.3012e6)

def main():

    D_MAX = 40
    POINTS_PER_DIM = 60

    all_obstacles_file_path = "all_keji_obstacles.gpkg"
    output_dir = "output"

    if not os.path.exists(all_obstacles_file_path):
        print(f"❌ Error: Input file not found at {all_obstacles_file_path}")
        return

    gdf_original = gpd.read_file(all_obstacles_file_path)

    try:

        # -----------------------------------------------------
        # 1️⃣ Rotate
        # -----------------------------------------------------

        gdf_rotated, start_rot, target_rot, angle = rotate_mission_space(
            gdf=gdf_original,
            start_p=start_global,
            target_p=target_global,
            output_dir=output_dir
        )

        # -----------------------------------------------------
        # 2️⃣ Translate to local origin
        # -----------------------------------------------------

        gdf_local, start_local, target_local, ox, oy = translate_to_local_origin(
            global_gdf=gdf_rotated,
            global_start_p=start_rot,
            global_target_p=target_rot
        )

        # -----------------------------------------------------
        # 3️⃣ Clean Obstacles
        # -----------------------------------------------------

        gdf_sharp = sharpen_obstacle_corners(
            gdf_round=gdf_local,
            tolerance=2.0
        )

        gdf_cleaned, _ = clean_and_merge_obstacles_from_file(
            gdf_to_clean_and_merge=gdf_sharp,
            min_distance=8
        )

        # -----------------------------------------------------
        # 4️⃣ Final positive shift
        # -----------------------------------------------------

        current_obs_min_x = gdf_cleaned.geometry.bounds['minx'].min()
        current_obs_min_y = gdf_cleaned.geometry.bounds['miny'].min()

        current_min_x = min(current_obs_min_x, start_local[0])
        current_min_y = min(current_obs_min_y, start_local[1])

        shift_x = PADDING_AT_BOUNDARY - current_min_x
        shift_y = PADDING_AT_BOUNDARY - current_min_y

        gdf_final_ready = gdf_cleaned.translate(xoff=shift_x, yoff=shift_y)
        start_final = (start_local[0] + shift_x, start_local[1] + shift_y)
        target_final = (target_local[0] + shift_x, target_local[1] + shift_y)

        # -----------------------------------------------------
        # 5️⃣ Generate Initial Poisson Points
        # -----------------------------------------------------

        dimension_points_raw, slices, mission_boundary = generate_waypoint_constraints(
            gdf_obs=gdf_final_ready,
            start_p=start_final,
            target_p=target_final,
            D_max=D_MAX,
            points_per_dim=POINTS_PER_DIM
        )

        forbidden_zone = gdf_final_ready.geometry.buffer(2.0).union_all()

        # -----------------------------------------------------
        # 6️⃣ Enforce Backward Reachability
        # -----------------------------------------------------

        dimension_points = enforce_full_reachability(
            dimension_points=dimension_points_raw,
            slices=slices,
            mission_boundary=mission_boundary,
            forbidden_zone=forbidden_zone,
            start_p=start_final,
            target_p=target_final,
            points_per_dim=POINTS_PER_DIM
        )

        # -----------------------------------------------------
        # 7️⃣ Convert dict → DataFrame
        # -----------------------------------------------------

        # -----------------------------------------
        # Compute row slices
        # -----------------------------------------
        row_slices = compute_row_slices(mission_boundary, D_MAX)

        # -----------------------------------------------------
        # 📊 GRID STRUCTURE DIAGNOSTICS
        # -----------------------------------------------------

        print("\n================ GRID STRUCTURE INFO ================")

        # Number of dimensions and rows
        num_dimensions = len(slices)
        num_rows = len(row_slices)

        print(f"Number of Dimensions (Columns): {num_dimensions}")
        print(f"Number of Rows:                {num_rows}")

        # Dimension width (should be uniform)
        dim_widths = []
        for s in slices:
            xl, xr = s['range']
            dim_widths.append(xr - xl)

        avg_dim_width = sum(dim_widths) / len(dim_widths)

        print(f"Average Dimension Width (Δx):  {avg_dim_width:.4f} m")

        # Optional: Check if perfectly uniform
        min_dim_width = min(dim_widths)
        max_dim_width = max(dim_widths)

        print(f"Min Dimension Width:           {min_dim_width:.4f} m")
        print(f"Max Dimension Width:           {max_dim_width:.4f} m")

        # Row height (should be uniform)
        row_heights = []
        for r in row_slices:
            row_heights.append(r["y_max"] - r["y_min"])

        avg_row_height = sum(row_heights) / len(row_heights)

        print(f"Average Row Height (Δy):       {avg_row_height:.4f} m")

        min_row_height = min(row_heights)
        max_row_height = max(row_heights)

        print(f"Min Row Height:                {min_row_height:.4f} m")
        print(f"Max Row Height:                {max_row_height:.4f} m")

        # Total grid extent
        minx, miny, maxx, maxy = mission_boundary.bounds

        print(f"\nMission Width  (Total X span): {maxx - minx:.4f} m")
        print(f"Mission Height (Total Y span): {maxy - miny:.4f} m")

        print("=====================================================\n")

        # -----------------------------------------
        # Convert dict → DataFrame + assign row_id
        # -----------------------------------------

        all_records = []

        for d in range(D_MAX):
            for p in dimension_points[d]:

                y_val = p['y_0']

                # Find row band
                for row_info in row_slices:
                    if row_info["y_min"] <= y_val <= row_info["y_max"]:
                        p["row_id"] = row_info["row_id"]
                        break

                all_records.append(p)

        df_pts = pd.DataFrame(all_records)

        df_meta = pd.DataFrame([
            {
                'dimension_id': d,
                'x_start': slices[d]['range'][0],
                'x_end': slices[d]['range'][1],
                'waypoint_count': POINTS_PER_DIM
            }
            for d in range(D_MAX)
        ])

        # -----------------------------------------
        # Save Row Metadata
        # -----------------------------------------

        df_rows = pd.DataFrame(row_slices)

        row_metadata_path = os.path.join(output_dir, f"row_metadata_D{D_MAX}.csv")
        df_rows.to_csv(row_metadata_path, index=False)

        print(f"✔ Row metadata saved to: {row_metadata_path}")

        # -----------------------------------------------------
        # 🔢 Assign local_id Based on Forward Connectivity
        # -----------------------------------------------------

        print("▶ Assigning local_id based on forward connectivity...")

        # Convert df_pts → dimension grouped dictionary
        dim_grouped = {
            d: df_pts[df_pts['dimension_id'] == d].to_dict('records')
            for d in range(D_MAX)
        }

        # Dictionary to hold reordered points
        reordered_records = []

        for d in range(D_MAX):

            current_points = dim_grouped[d]

            if d < D_MAX - 1:
                next_points = dim_grouped[d + 1]

                for p in current_points:

                    p_geom = Point(p['x_0'], p['y_0'])

                    connection_count = 0

                    for n in next_points:
                        n_geom = Point(n['x_0'], n['y_0'])
                        if not LineString([p_geom, n_geom]).intersects(forbidden_zone):
                            connection_count += 1

                    p["forward_connectivity"] = connection_count

            else:
                # Final dimension → connectivity to target
                for p in current_points:
                    p_geom = Point(p['x_0'], p['y_0'])
                    if not LineString([p_geom, Point(target_final)]).intersects(forbidden_zone):
                        p["forward_connectivity"] = 1
                    else:
                        p["forward_connectivity"] = 0

            # -------------------------------------------------
            # Sort by connectivity (descending)
            # -------------------------------------------------
            sorted_points = sorted(
                current_points,
                key=lambda x: x["forward_connectivity"],
                reverse=True
            )

            # Assign local_id
            for local_idx, p in enumerate(sorted_points):
                p["local_id"] = local_idx

            reordered_records.extend(sorted_points)

        # Replace df_pts with sorted version
        df_pts = pd.DataFrame(reordered_records)

        print("✔ local_id assignment complete.")

        df_pts = build_192bit_connectivity(
            df_pts,
            forbidden_zone,
            D_MAX,
            target_final
        )

        # -----------------------------------------------------
        # 8️⃣ Generate Connectivity
        # -----------------------------------------------------

        var_connectivity_csv = os.path.join(output_dir, f"kernel_connectivity_D{D_MAX}.csv")
        df_pts.to_csv(var_connectivity_csv, index=False)

        print("✔ Connectivity generated successfully.")

        waypoint_with_rows_path = os.path.join(output_dir, f"waypoints_with_rows_D{D_MAX}.csv")
        df_pts.to_csv(waypoint_with_rows_path, index=False)

        print(f"✔ Waypoints with row_id saved to: {waypoint_with_rows_path}")

        # -----------------------------------------------------
        # 9️⃣ Visualization
        # -----------------------------------------------------

        visualize_search_space_structure(
            df_pts,
            df_meta,
            row_slices,
            gdf_final_ready,
            start_final,
            target_final
        )

        visualize_kernel_connectivity_individuals(
            df_pts,
            df_meta,
            row_slices,
            gdf_final_ready,
            start_final,
            target_final,
            num_individuals=30
        )

        print("✔ Pipeline completed successfully.")

    except Exception as e:
        print(f"❌ An error occurred: {e}")


if __name__ == "__main__":
    main()


### Sample logs
# --- Rotation Analysis ---
# Original Vector Angle: 12.09°
# Applied Rotation: -12.09°
# New Start:  13369600.00, 4300600.00
# New Target: 13372463.56, 4300600.00 (Y should match Start)
# ✔ Rotated space saved to: output/mission_space_rotated_rot_12_deg.gpkg
# ✔ Metadata saved to: output/rotation_metadata_rot_12_deg.csv
# --- Translation Analysis ---
# Global Offsets: X=13369557.13180794, Y=4300066.786576581
# Local Start: 42.8682, 533.2134
# Local Target: 2906.4324, 533.2134
# ✔ Translated space saved to: output/mission_space_local_origin.gpkg
# ✔ Offset metadata saved to: output/global_offsets.csv
# 📊 Final Bounds Check: MinX=0.000000, MinY=0.000000
# ✔ Sharpened geometries saved to: output/mission_space_sharp_corners.gpkg
# ✔ Original count: 116 | Merged count: 93
# 🔄 Normalizing for Waypoint Gen: Shifting by X=50.4957, Y=50.4993
# --- Checking for starvation in 30 dimensions ---
# --- Final Eligibility Filter ---
# ✔ Search space complete. Final point count: 1879
# 📊 Final CSV Check: Min X=93.3639, Min Y=44.0067
# DEBUG: Search space produced 30 dimensions.
# ✔ Kernel connectivity saved to: output/kernel_connectivity_D30.csv
# ✔ Structure visualization saved to: output/search_space_structure.png
# ▶ Indiv #1 | Hops: 14 | Dims: [0, 2, 5, 6, 10, 12, 16, 17, 18, 18, 21, 25, 28, 29]
# ▶ Indiv #2 | Hops: 19 | Dims: [0, 2, 6, 6, 6, 10, 13, 14, 15, 15, 17, 18, 22, 23, 24, 25, 28, 28, 29]
# ▶ Indiv #3 | Hops: 17 | Dims: [0, 2, 2, 2, 5, 6, 10, 13, 16, 17, 19, 21, 21, 21, 24, 27, 29]
# ▶ Indiv #4 | Hops: 15 | Dims: [0, 4, 6, 8, 9, 13, 14, 15, 17, 18, 19, 23, 26, 28, 29]
# ▶ Indiv #5 | Hops: 19 | Dims: [0, 4, 5, 6, 10, 10, 11, 13, 16, 20, 20, 21, 21, 25, 27, 27, 27, 27, 29]
# ▶ Indiv #6 | Hops: 17 | Dims: [0, 4, 6, 10, 12, 16, 18, 18, 18, 22, 24, 25, 26, 27, 27, 27, 29]
# ▶ Indiv #7 | Hops: 12 | Dims: [0, 2, 4, 7, 11, 15, 17, 20, 22, 26, 28, 29]
# ▶ Indiv #8 | Hops: 17 | Dims: [0, 2, 4, 5, 8, 10, 11, 13, 15, 19, 22, 25, 25, 26, 27, 27, 29]
# ▶ Indiv #9 | Hops: 13 | Dims: [0, 4, 5, 6, 10, 12, 16, 19, 22, 24, 26, 27, 29]
# ▶ Indiv #10 | Hops: 11 | Dims: [0, 2, 6, 10, 11, 12, 16, 18, 22, 26, 29]
# Local: (93.36385047262581, 583.7127077607985) -> Global: (13369600.00, 4300600.00)