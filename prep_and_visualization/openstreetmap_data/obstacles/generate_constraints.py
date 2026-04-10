import math
import random

from matplotlib import pyplot as plt, patches
from shapely import LineString

from find_boundary_points import find_rotated_rectangular_boundary
from waypoints_and_regions import get_side_of_line_determinant, divide_search_space_into_dimensions

import os
import numpy as np
import pandas as pd
import geopandas as gpd
from shapely.geometry import Point, Polygon
from scipy.spatial import KDTree

def generate_hardware_constraints(gpkg_input_path, output_dir="output"):
    """
    Reads waypoints and calculates the binary safe-side constraints
    for FPGA-based collision avoidance.
    """
    # Load the connectivity data
    gdf = gpd.read_file(gpkg_input_path)

    constraint_records = []

    for index, row in gdf.iterrows():
        # Current Waypoint (The Node)
        p_0 = (row['x_0'], row['y_0'])

        # Neighboring Waypoints (The Lines)
        p_minus_1 = (row['x_minus_1'], row['y_minus_1'])
        p_plus_1 = (row['x_plus_1'], row['y_plus_1'])

        # The Obstacle Corner (The reference point)
        p_parent = (row['parent_x'], row['parent_y'])

        # Calculate sides for both boundary lines
        # Line 1: x_minus_1 to x_0
        obstacle_side_1 = get_side_of_line_determinant(p_minus_1, p_0, p_parent)

        # Line 2: x_0 to x_plus_1
        obstacle_side_2 = get_side_of_line_determinant(p_0, p_plus_1, p_parent)

        # Apply your logic:
        # If side is -1 (Right) or 0 (On line) -> Safe Side is 1
        # If side is 1 (Left) -> Safe Side is 0
        safe_side_1 = 1 if obstacle_side_1 <= 0 else 0
        safe_side_2 = 1 if obstacle_side_2 <= 0 else 0

        constraint_records.append({
            'obstacle_id': int(row['obstacle_id']),
            'x_0': row['x_0'],
            'y_0': row['y_0'],
            'safe_side_line_1': safe_side_1,
            'safe_side_line_2': safe_side_2
            ##The lines below have been commented out, deemed unnecessary for now.
            ,
            # We keep the line definitions for the FPGA to use in real-time
            'x_m1': row['x_minus_1'], 'y_m1': row['y_minus_1'],
            'x_p1': row['x_plus_1'], 'y_p1': row['y_plus_1']
        })

    # Convert to DataFrame
    df_constraints = pd.DataFrame(constraint_records)

    # Save to CSV for the MPSoC project
    os.makedirs(output_dir, exist_ok=True)
    output_path = os.path.join(output_dir, "fpga_waypoint_constraints.csv")
    df_constraints.to_csv(output_path, index=False)

    print(f"✔ Hardware constraints generated: {len(df_constraints)} waypoints.")
    print(f"✔ Saved to: {output_path}")

    return df_constraints

def generate_hybrid_hardware_constraints(gpkg_waypoint_path, gpkg_obstacles_path, D, output_dir="output"):
    """
    Combines corner waypoints with free-space infill waypoints.
    """
    # 1. Load Data
    gdf_wps = gpd.read_file(gpkg_waypoint_path)
    gdf_obs = gpd.read_file(gpkg_obstacles_path)

    # Create a single unioned geometry of all obstacles with a 5m buffer for fast checking
    # This represents the "Forbidden Zone"
    forbidden_zone = gdf_obs.geometry.buffer(5.0).union_all()

    constraint_records = []

    # --- PART A: Process Corner Waypoints ---
    for index, row in gdf_wps.iterrows():
        p_0 = (row['x_0'], row['y_0'])
        p_m1 = (row['x_minus_1'], row['y_minus_1'])
        p_p1 = (row['x_plus_1'], row['y_plus_1'])
        p_parent = (row['parent_x'], row['parent_y'])

        side_1 = get_side_of_line_determinant(p_m1, p_0, p_parent)
        side_2 = get_side_of_line_determinant(p_0, p_p1, p_parent)

        constraint_records.append({
            'x_0': row['x_0'], 'y_0': row['y_0'],
            'safe_side_line_1': 1 if side_1 <= 0 else 0,
            'safe_side_line_2': 1 if side_2 <= 0 else 0,
            'x_m1': row['x_minus_1'], 'y_m1': row['y_minus_1'],
            'x_p1': row['x_plus_1'], 'y_p1': row['y_plus_1'],
            'is_corner': 1  # Logic check REQUIRED
        })

    # --- PART B: Process Free-Space Infill ---
    # Determine bounds from obstacles
    minx, miny, maxx, maxy = gdf_obs.total_bounds

    # Create a grid based on D dimensions and a vertical resolution (e.g., every 20m)
    x_steps = np.linspace(minx, maxx, D * 2)  # D*2 to ensure density
    y_steps = np.linspace(miny, maxy, 50)  # 50 vertical slices

    print("Generating free-space infill waypoints...")
    for x in x_steps:
        for y in y_steps:
            p_test = Point(x, y)
            # Only add if it's NOT in the forbidden zone
            if not p_test.within(forbidden_zone):
                constraint_records.append({
                    'x_0': x, 'y_0': y,
                    'safe_side_line_1': 0, 'safe_side_line_2': 0,  # Ignored for non-corners
                    'x_m1': 0, 'y_m1': 0, 'x_p1': 0, 'y_p1': 0,
                    'is_corner': 0  # Logic check BYPASSED
                })

    df = pd.DataFrame(constraint_records)

    # Save raw constraints
    os.makedirs(output_dir, exist_ok=True)
    raw_path = os.path.join(output_dir, "fpga_hybrid_constraints_raw.csv")
    df.to_csv(raw_path, index=False)

    # Re-run the division logic on the hybrid set
    return divide_search_space_into_dimensions(raw_path, D, output_dir)

def generate_rotated_infill_constraints(gpkg_rotated_path, start_p, target_p, D_count=20, y_resolution=25,
                                        output_dir="output"):
    """
    Divides the rotated mission space into D_count vertical dimensions.
    Fills each dimension with uniformly distributed waypoints that are
    safe (inside hull, outside obstacles).
    """
    # 1. Load Data
    gdf_obs = gpd.read_file(gpkg_rotated_path)
    mission_boundary = find_rotated_rectangular_boundary(gdf_obs)

    # 5m buffer around obstacles to ensure the UAV doesn't scrape edges
    forbidden_zone = gdf_obs.geometry.buffer(5.0).union_all()

    # 2. Define the X-Range of the Mission
    # Since it's rotated, we go from Start X to Target X
    x_min, x_max = start_p[0], target_p[0]

    # Calculate vertical bounds for sampling
    bounds = mission_boundary.bounds  # [minx, miny, maxx, maxy]
    y_min, y_max = bounds[1], bounds[3]
    y_steps = np.linspace(y_min, y_max, y_resolution)

    # Define vertical partition lines (Dimensions)
    # We create D_count bins between start and target
    dim_boundaries = np.linspace(x_min, x_max, D_count + 1)

    final_records = []
    dimension_summary = []

    print(f"--- Generating Infill Search Space ({D_count} Dimensions) ---")

    # 3. Iterate through Dimensions
    for d_idx in range(D_count):
        d_start = dim_boundaries[d_idx]
        d_end = dim_boundaries[d_idx + 1]
        x_center = (d_start + d_end) / 2

        valid_points_in_dim = 0

        # Vertical Scan in this dimension
        for y in y_steps:
            pt = Point(x_center, y)

            # Constraint Check: Inside Hexagon AND Outside Obstacle Buffers
            if pt.within(mission_boundary) and not pt.within(forbidden_zone):
                final_records.append({
                    'x_0': x_center,
                    'y_0': y,
                    'safe_side_line_1': 0,  # Not applicable for infill
                    'safe_side_line_2': 0,
                    'x_m1': 0, 'y_m1': 0, 'x_p1': 0, 'y_p1': 0,  # Not applicable
                    'is_corner': 0,
                    'dimension_id': d_idx
                })
                valid_points_in_dim += 1

        # Summary for this dimension
        dimension_summary.append({
            'dimension_id': d_idx,
            'x_start': d_start,
            'x_end': d_end,
            'x_center': x_center,
            'waypoint_count': valid_points_in_dim
        })

    # 4. Save Results
    df_final = pd.DataFrame(final_records)
    df_summary = pd.DataFrame(dimension_summary)

    os.makedirs(output_dir, exist_ok=True)

    # Descriptive naming based on rotation/dimension count
    csv_name = f"infill_constraints_D{D_count}_rotated.csv"
    meta_name = f"infill_metadata_D{D_count}_rotated.csv"

    df_final.to_csv(os.path.join(output_dir, csv_name), index=False)
    df_summary.to_csv(os.path.join(output_dir, meta_name), index=False)

    print(f"✔ Generated {len(df_final)} total infill waypoints.")
    print(f"✔ Constraints saved to: {csv_name}")
    print(f"✔ Metadata saved to: {meta_name}")

    return df_final, df_summary


def generate_corners_logic(gdf_obs, x_min, x_max, offset=5.0, radius_for_merge=3.0):
    """
    Generates waypoints only at SIGNIFICANT corners.
    Filters out vertices that form smooth curves or rounded edges.
    """
    corner_list = []
    x_start = x_min[0] if isinstance(x_min, (list, np.ndarray, tuple)) else x_min
    x_end = x_max[0] if isinstance(x_max, (list, np.ndarray, tuple)) else x_max

    # 1. Merge and simplify
    unified_obs = gdf_obs.geometry.unary_union

    # 2. INCREASE SIMPLIFICATION TOLERANCE
    # A tolerance of 0.5m to 1.0m will flatten most small curves/rounded bits
    # into a single sharp corner while keeping the general obstacle shape.
    clean_unified = unified_obs.simplify(1.0, preserve_topology=True)

    polys = clean_unified.geoms if hasattr(clean_unified, 'geoms') else [clean_unified]

    for poly in polys:
        if not isinstance(poly, Polygon): continue

        coords = list(poly.exterior.coords)
        if coords[0] == coords[-1]: coords = coords[:-1]

        n = len(coords)
        for i in range(n):
            curr = np.array(coords[i])
            prev_p = np.array(coords[i - 1])
            next_p = np.array(coords[(i + 1) % n])

            # Calculate vectors
            v1 = prev_p - curr
            v2 = next_p - curr

            n1 = np.linalg.norm(v1)
            n2 = np.linalg.norm(v2)
            if n1 < 1e-6 or n2 < 1e-6: continue

            # --- ANGLE FILTERING ---
            # Calculate the angle between the two edges.
            # If the angle is very flat (near 180 degrees), it's part of a curve
            # or a straight line, NOT a corner we want to navigate around.
            dot = np.dot(v1, v2) / (n1 * n2)
            angle_deg = np.degrees(np.arccos(np.clip(dot, -1.0, 1.0)))

            # If the angle is > 160 deg, it's basically a straight line or a
            # very subtle curve point. Skip it.
            if angle_deg > 160:
                continue

            # Bisector logic
            bisector = (v1 / n1) + (v2 / n2)
            if np.linalg.norm(bisector) < 1e-7:
                bisector = np.array([-v1[1] / n1, v1[0] / n1])
            else:
                bisector /= np.linalg.norm(bisector)

            if poly.contains(Point(curr + bisector * 0.1)):
                bisector = -bisector

            wp_x, wp_y = curr + bisector * offset

            if x_start <= wp_x <= x_end:
                corner_list.append((float(wp_x), float(wp_y)))

    if not corner_list:
        return pd.DataFrame(columns=['x', 'y'])

    # 3. Aggressive Spatial Deduplication
    # Group points that are extremely close (e.g., within 20cm - radius_for_merge)
    # and pick the centroid or the first point.
    df_raw = pd.DataFrame(corner_list, columns=['x', 'y'])
    if len(df_raw) > 1:
        # Use a KDTree to find clusters within a 0.2m radius (radius_for_merge)
        tree = KDTree(df_raw[['x', 'y']].values)
        indices_to_keep = []
        already_processed = set()

        for idx, row in df_raw.iterrows():
            if idx in already_processed:
                continue

            # Find all neighbors within 0.2 meters - radius_for_merge
            neighbors = tree.query_ball_point([row['x'], row['y']], r=radius_for_merge)
            indices_to_keep.append(idx)
            already_processed.update(neighbors)

        df_unique = df_raw.iloc[indices_to_keep].reset_index(drop=True)
    else:
        df_unique = df_raw

    return df_unique


def allocate_even_dimensions(x_min, x_max, D_max):
    """
    Step 4 (Simplified): Create exactly D_max slices of equal width
    across the entire search space.
    """
    total_width = x_max - x_min
    dim_width = total_width / D_max

    even_slices = []
    for i in range(D_max):
        xl = x_min + (i * dim_width)
        xr = xl + dim_width
        even_slices.append({
            'range': (xl, xr),
            'id': i
        })
    return even_slices


def identify_obstacle_intervals(gdf_obs, x_min_allowed, x_max_allowed):
    """Step 1: Extract and clip X-intervals of obstacles."""
    obs_intervals = []
    for _, r in gdf_obs.iterrows():
        b = r.geometry.bounds
        if b[2] > x_min_allowed:
            start_x = max(b[0], x_min_allowed)
            end_x = min(b[2], x_max_allowed)
            if start_x < end_x:
                obs_intervals.append([start_x, end_x])
    obs_intervals.sort()
    return obs_intervals


def merge_x_intervals(obs_intervals, grouping_threshold=10.0):
    """Step 2: Merge overlapping or nearby obstacle X-zones."""
    if not obs_intervals:
        return []

    merged = []
    curr_s, curr_e = obs_intervals[0]
    for n_s, n_e in obs_intervals[1:]:
        if n_s <= curr_e + grouping_threshold:
            curr_e = max(curr_e, n_e)
        else:
            merged.append((curr_s, curr_e))
            curr_s, curr_e = n_s, n_e
    merged.append((curr_s, curr_e))
    return merged


def create_x_slices(merged_zones, x_min, x_max):
    """Step 3: Define a continuous list of transit and obstacle slices."""
    all_slices = []
    last_x = x_min

    for z_s, z_e in merged_zones:
        if z_s > last_x + 1.0:
            all_slices.append({'range': (last_x, z_s), 'type': 'transit', 'weight': 1.0})
        all_slices.append({'range': (z_s, z_e), 'type': 'obs', 'weight': 3.0})
        last_x = z_e

    if last_x < x_max:
        all_slices.append({'range': (last_x, x_max), 'type': 'transit', 'weight': 1.0})
    return all_slices


def allocate_dimensions(all_slices, D_max):
    """Step 4: Calculate exactly how many D-slices each X-slice gets."""
    total_weighted_area = sum((s['range'][1] - s['range'][0]) * s['weight'] for s in all_slices)

    for s in all_slices:
        width = s['range'][1] - s['range'][0]
        s['float_count'] = ((width * s['weight']) / total_weighted_area) * D_max
        s['count'] = max(1, int(np.floor(s['float_count'])))

    # Remainder distribution to hit D_max exactly
    while sum(s['count'] for s in all_slices) < D_max:
        target = max(all_slices, key=lambda x: x['float_count'] - x['count'])
        target['count'] += 1
    return all_slices


def populate_dimension_points(slice_info, dim_id, df_corners, mission_boundary, forbidden_zone, y_steps):
    """Step 5: Generate the actual records for a single dimension."""
    z_s, z_e = slice_info['range']
    dim_width = (z_e - z_s) / slice_info['count']

    records = []
    # Calculate this sub-dimension's specific bounds
    # (Note: This is called inside a loop over slice_info['count'])
    # To keep it clean, we calculate xl/xr based on an internal index
    return records  # Helper logic moved back to main loop for context

# def filter_eligible_points(df_pts, forbidden_zone, D_count):
#     """
#     A point is eligible if it can connect to at least one neighbor
#     in the [0..4] x [-2..2] kernel.
#     """
#     # Group points by dimension
#     points_by_dim = {d: df_pts[df_pts['dimension_id'] == d].sort_values('y_0').to_dict('records')
#                      for d in range(D_count)}
#
#     eligible_indices = []
#
#     for d in range(D_count):
#         curr_pts = points_by_dim[d]
#         for p_idx, p_curr_dict in enumerate(curr_pts):
#             p_curr = Point(p_curr_dict['x_0'], p_curr_dict['y_0'])
#             found_connection = False
#
#             # Scan the 5x5 kernel
#             for dx in range(5):
#                 target_d = d + dx
#                 if target_d >= D_count: continue
#
#                 target_pts = points_by_dim[target_d]
#                 for dy in range(-2, 3):
#                     if dx == 0 and dy == 0: continue
#
#                     t_idx = p_idx + dy
#                     if 0 <= t_idx < len(target_pts):
#                         p_target = Point(target_pts[t_idx]['x_0'], target_pts[t_idx]['y_0'])
#                         if not LineString([p_curr, p_target]).intersects(forbidden_zone):
#                             found_connection = True
#                             break
#                 if found_connection: break
#
#             if found_connection:
#                 eligible_indices.append(p_curr_dict)
#
#     return pd.DataFrame(eligible_indices)


def verify_final_dimension_los(csv_path, gdf_obs, target_x, target_y, buffer_dist=2.0):
    """
    Verifies that all points in the final dimension have clear line-of-sight
    to the target point (no obstacle intersection).

    Parameters:
        csv_path (str): Path to search space CSV file
        gdf_obs (GeoDataFrame): Obstacles GeoDataFrame
        target_x (float): Target X coordinate
        target_y (float): Target Y coordinate
        buffer_dist (float): Buffer distance used around obstacles (default 2.0)

    Returns:
        bool: True if all points have clear LOS, False otherwise
    """

    # -------------------------------------------------
    # 1️⃣ Load CSV
    # -------------------------------------------------
    df = pd.read_csv(csv_path)

    if df.empty:
        print("❌ CSV file is empty.")
        return False

    # -------------------------------------------------
    # 2️⃣ Determine Final Dimension
    # -------------------------------------------------
    final_dim = df['dimension_id'].max()
    df_final_dim = df[df['dimension_id'] == final_dim]

    if df_final_dim.empty:
        print(f"❌ No points found in final dimension {final_dim}.")
        return False

    print(f"\n🔍 Checking Dimension {final_dim}")
    print(f"Total points in final dimension: {len(df_final_dim)}")

    # -------------------------------------------------
    # 3️⃣ Build Forbidden Zone
    # -------------------------------------------------
    forbidden_zone = gdf_obs.geometry.buffer(buffer_dist).union_all()

    target_point = Point(target_x, target_y)

    # -------------------------------------------------
    # 4️⃣ Check Line-of-Sight for Each Point
    # -------------------------------------------------
    valid_count = 0
    invalid_points = []

    for idx, row in df_final_dim.iterrows():
        p = Point(row['x_0'], row['y_0'])
        path = LineString([p, target_point])

        if not path.intersects(forbidden_zone):
            valid_count += 1
        else:
            invalid_points.append((row['x_0'], row['y_0']))

    # -------------------------------------------------
    # 5️⃣ Results
    # -------------------------------------------------
    print(f"✔ Valid LOS points: {valid_count}")
    print(f"❌ Invalid LOS points: {len(invalid_points)}")

    if invalid_points:
        print("\n⚠️ Points that FAIL LOS:")
        for p in invalid_points[:10]:  # print first 10 only
            print(f"   {p}")

    if valid_count == len(df_final_dim):
        print("\n✅ ALL points in final dimension have clear LOS to target.")
        return True
    else:
        print("\n❌ Some points DO NOT have clear LOS to target.")
        return False


def filter_eligible_points(df_pts, forbidden_zone, D_count):
    points_by_dim = {d: df_pts[df_pts['dimension_id'] == d].sort_values('y_0').to_dict('records')
                     for d in range(D_count)}
    eligible_records = []

    for d in range(D_count):
        curr_pts = points_by_dim[d]
        if d == D_count - 1:
            eligible_records.extend(curr_pts)
            continue

        for p_idx, p_curr_dict in enumerate(curr_pts):
            p_curr = Point(p_curr_dict['x_0'], p_curr_dict['y_0'])
            found_path = False

            for dx in range(5):  # Now including dx=0
                target_d = d + dx
                if target_d >= D_count: continue
                target_pts = points_by_dim[target_d]

                for dy in range(-2, 3):
                    if dx == 0 and dy == 0: continue
                    t_idx = p_idx + dy
                    if 0 <= t_idx < len(target_pts):
                        p_t = target_pts[t_idx]
                        # ENFORCEMENT: If same dimension, MUST move forward in X
                        if dx == 0 and p_t['x_0'] < p_curr_dict['x_0']:
                            continue

                        p_target = Point(p_t['x_0'], p_t['y_0'])
                        if not LineString([p_curr, p_target]).intersects(forbidden_zone):
                            found_path = True
                            break
                if found_path: break

            if found_path:
                eligible_records.append(p_curr_dict)

    return pd.DataFrame(eligible_records)

def compute_row_slices(mission_boundary, D_max):
    """
    Divides mission boundary vertically into D_max horizontal bands.
    Row 0 is TOP band.
    Row D_max-1 is BOTTOM band.
    """

    minx, miny, maxx, maxy = mission_boundary.bounds
    total_height = maxy - miny
    band_height = total_height / D_max

    row_slices = []

    for r in range(D_max):
        y_top = maxy - (r * band_height)
        y_bottom = y_top - band_height

        row_slices.append({
            "row_id": r,
            "y_min": y_bottom,
            "y_max": y_top
        })

    return row_slices


def generate_waypoint_constraints(
        gdf_obs,
        start_p,
        target_p,
        D_max=40,
        points_per_dim=60,
        output_dir="output"
):

    mission_boundary = find_rotated_rectangular_boundary(gdf_obs)
    x_min, x_max = start_p[0], target_p[0]
    forbidden_zone = gdf_obs.geometry.buffer(2.0).union_all()

    slices = allocate_even_dimensions(x_min, x_max, D_max)

    start_pt_geom = Point(start_p)
    target_pt_geom = Point(target_p)

    # -------------------------------------------------------
    # Precompute Next-Dimension Placeholder
    # -------------------------------------------------------

    dimension_points = {}

    for s in slices:

        curr_id = s['id']
        xl, xr = s['range']

        slice_points = []

        # =====================================================
        # 2️⃣ Fill With Uniform 2D Grid Infill
        # =====================================================

        remaining = points_per_dim - len(slice_points)

        if remaining > 0:

            # Build slice rectangle
            slice_rect = Polygon([
                (xl, mission_boundary.bounds[1]),
                (xr, mission_boundary.bounds[1]),
                (xr, mission_boundary.bounds[3]),
                (xl, mission_boundary.bounds[3])
            ])

            # Compute free region
            free_region = slice_rect.intersection(mission_boundary).difference(forbidden_zone)

            if not free_region.is_empty:

                # Adaptive spacing
                slice_area = free_region.area
                spacing = math.sqrt(slice_area / (remaining * 1.5))

                poisson_pts = poisson_disk_sample_polygon(
                    free_region,
                    min_dist=spacing,
                    max_points=remaining
                )

                for x, y in poisson_pts:
                    slice_points.append({
                        'x_0': float(x),
                        'y_0': float(y),
                        'is_corner': 0,
                        'dimension_id': curr_id
                    })

        # FINAL STRICT CLAMP
        slice_points = slice_points[:points_per_dim]

        # 🔥 ADD THIS BACK
        dimension_points[curr_id] = slice_points
    # =========================================================
    # 3️⃣ Enforce Forward Connectivity
    # =========================================================

    for d in range(D_max - 1):

        curr_pts = dimension_points[d]
        next_pts = dimension_points[d + 1]

        valid_curr = []

        for p_dict in curr_pts:

            p_curr = Point(p_dict['x_0'], p_dict['y_0'])

            connected = False

            for n_dict in next_pts:
                p_next = Point(n_dict['x_0'], n_dict['y_0'])

                if not LineString([p_curr, p_next]).intersects(forbidden_zone):
                    connected = True
                    break

            if connected:
                valid_curr.append(p_dict)

        # If pruning reduced count, refill uniformly
        while len(valid_curr) < points_per_dim:

            y_rand = random.uniform(
                mission_boundary.bounds[1],
                mission_boundary.bounds[3]
            )

            xl, xr = slices[d]['range']
            x_mid = (xl + xr) / 2

            p = Point(x_mid, y_rand)

            if p.within(mission_boundary) and not p.within(forbidden_zone):
                valid_curr.append({
                    'x_0': x_mid,
                    'y_0': y_rand,
                    'is_corner': 0,
                    'dimension_id': d
                })

        dimension_points[d] = valid_curr[:points_per_dim]

    # =========================================================
    # 4️⃣ Start / Target Dimension Enforcement
    # =========================================================

    # Start dimension
    first_dim = dimension_points[0]
    dimension_points[0] = [
        p for p in first_dim
        if not LineString([start_pt_geom, Point(p['x_0'], p['y_0'])]).intersects(forbidden_zone)
    ][:points_per_dim]

    # Final dimension
    last_dim = dimension_points[D_max - 1]
    dimension_points[D_max - 1] = [
        p for p in last_dim
        if not LineString([Point(p['x_0'], p['y_0']), target_pt_geom]).intersects(forbidden_zone)
    ][:points_per_dim]

    # =========================================================
    # 5️⃣ Assemble Final DataFrame
    # =========================================================

    all_records = []
    for d in range(D_max):
        all_records.extend(dimension_points[d])

    df_final = pd.DataFrame(all_records)

    df_meta = pd.DataFrame([
        {
            'dimension_id': d,
            'x_start': slices[d]['range'][0],
            'x_end': slices[d]['range'][1],
            'waypoint_count': points_per_dim
        }
        for d in range(D_max)
    ])

    os.makedirs(output_dir, exist_ok=True)

    search_space_path = os.path.join(output_dir, f"even_space_D{D_max}.csv")
    df_final.to_csv(search_space_path, index=False)

    metadata_path = os.path.join(output_dir, f"variable_corners_metadata_D{D_max}.csv")
    df_meta.to_csv(metadata_path, index=False)

    print(f"✔ Search space complete. Strict {points_per_dim} per dimension.")

    return dimension_points, slices, mission_boundary


def poisson_disk_sample_polygon(polygon, min_dist, max_points):
    """
    Blue-noise sampling inside arbitrary polygon.
    Ensures uniform coverage and minimum spacing.
    """

    samples = []

    minx, miny, maxx, maxy = polygon.bounds

    attempts = 0
    max_attempts = max_points * 50

    while len(samples) < max_points and attempts < max_attempts:
        attempts += 1

        x = random.uniform(minx, maxx)
        y = random.uniform(miny, maxy)

        p = Point(x, y)

        if not polygon.contains(p):
            continue

        too_close = False
        for sx, sy in samples:
            if (x - sx)**2 + (y - sy)**2 < min_dist**2:
                too_close = True
                break

        if not too_close:
            samples.append((x, y))

    return samples



def enforce_full_reachability(
        dimension_points,
        slices,
        mission_boundary,
        forbidden_zone,
        start_p,
        target_p,
        points_per_dim,
        max_attempts_per_dim=500
):
    """
    Ensures every point in the search space:
        - Final dimension: can connect to target
        - Intermediate dims: can connect to >=1 point in next dimension
        - First dimension: also must connect to start

    Repairs by resampling with Poisson sampling.
    """

    D_max = len(dimension_points)
    start_geom = Point(start_p)
    target_geom = Point(target_p)

    # ---------------------------------------------------------
    # Helper: generate one valid poisson point inside slice
    # ---------------------------------------------------------

    def generate_valid_point(d, require_connection_to=None, require_start=False):

        xl, xr = slices[d]['range']

        slice_rect = Polygon([
            (xl, mission_boundary.bounds[1]),
            (xr, mission_boundary.bounds[1]),
            (xr, mission_boundary.bounds[3]),
            (xl, mission_boundary.bounds[3])
        ])

        free_region = slice_rect.intersection(mission_boundary).difference(forbidden_zone)

        if free_region.is_empty:
            return None

        minx, miny, maxx, maxy = free_region.bounds

        for _ in range(50):
            x = random.uniform(minx, maxx)
            y = random.uniform(miny, maxy)
            p = Point(x, y)

            if not free_region.contains(p):
                continue

            # Target connectivity check
            if require_connection_to == "target":
                if LineString([p, target_geom]).intersects(forbidden_zone):
                    continue

            # Forward connectivity check
            if isinstance(require_connection_to, list):
                connected = False
                for pt in require_connection_to:
                    p2 = Point(pt['x_0'], pt['y_0'])
                    if not LineString([p, p2]).intersects(forbidden_zone):
                        connected = True
                        break
                if not connected:
                    continue

            # Start connectivity check
            if require_start:
                if LineString([start_geom, p]).intersects(forbidden_zone):
                    continue

            return {
                'x_0': float(x),
                'y_0': float(y),
                'is_corner': 0,
                'dimension_id': d
            }

        return None

    # ---------------------------------------------------------
    # BACKWARD PASS
    # ---------------------------------------------------------

    for d in reversed(range(D_max)):

        attempts = 0

        while True:

            if d == D_max - 1:
                # Final dimension → must connect to target
                valid = [
                    p for p in dimension_points[d]
                    if not LineString([
                        Point(p['x_0'], p['y_0']),
                        target_geom
                    ]).intersects(forbidden_zone)
                ]

                dimension_points[d] = valid

                while len(dimension_points[d]) < points_per_dim and attempts < max_attempts_per_dim:
                    new_pt = generate_valid_point(d, require_connection_to="target")
                    if new_pt:
                        dimension_points[d].append(new_pt)
                    attempts += 1

            else:
                # Intermediate dimensions
                next_pts = dimension_points[d + 1]

                valid = []

                for p in dimension_points[d]:
                    p_geom = Point(p['x_0'], p['y_0'])
                    connected = False

                    for n in next_pts:
                        n_geom = Point(n['x_0'], n['y_0'])
                        if not LineString([p_geom, n_geom]).intersects(forbidden_zone):
                            connected = True
                            break

                    if connected:
                        valid.append(p)

                dimension_points[d] = valid

                while len(dimension_points[d]) < points_per_dim and attempts < max_attempts_per_dim:

                    require_start = (d == 0)

                    new_pt = generate_valid_point(
                        d,
                        require_connection_to=next_pts,
                        require_start=require_start
                    )

                    if new_pt:
                        dimension_points[d].append(new_pt)

                    attempts += 1

            if len(dimension_points[d]) >= points_per_dim:
                break

            if attempts >= max_attempts_per_dim:
                print(f"⚠️ Dimension {d} could not be fully repaired.")
                break

        # Strict clamp
        dimension_points[d] = dimension_points[d][:points_per_dim]

    return dimension_points


def build_connectivity_mesh(
        dimension_points,
        forbidden_zone
):
    """
    Builds layered connectivity mesh.

    Returns:
        mesh: list of numpy arrays of shape (N_d, N_d+1)
              where mesh[d][i, j] = 1 if connectable
    """

    D = len(dimension_points)
    mesh_layers = []

    for d in range(D - 1):

        curr_pts = dimension_points[d]
        next_pts = dimension_points[d + 1]

        N_curr = len(curr_pts)
        N_next = len(next_pts)

        layer = np.zeros((N_curr, N_next), dtype=np.uint8)

        for i, p_dict in enumerate(curr_pts):

            p_i = Point(p_dict['x_0'], p_dict['y_0'])

            for j, n_dict in enumerate(next_pts):

                p_j = Point(n_dict['x_0'], n_dict['y_0'])

                segment = LineString([p_i, p_j])

                if not segment.intersects(forbidden_zone):
                    layer[i, j] = 1

        mesh_layers.append(layer)

    return mesh_layers

def build_connectivity_mesh_from_df(
        df_pts,
        forbidden_zone,
        D_max
):
    """
    Builds layered connectivity mesh using local_id indexing.

    Returns:
        mesh_layers: list of numpy arrays
    """

    mesh_layers = []

    for d in range(D_max - 1):

        curr_pts = (
            df_pts[df_pts['dimension_id'] == d]
            .sort_values('local_id')
            .to_dict('records')
        )

        next_pts = (
            df_pts[df_pts['dimension_id'] == d + 1]
            .sort_values('local_id')
            .to_dict('records')
        )

        N_curr = len(curr_pts)
        N_next = len(next_pts)

        layer = np.zeros((N_curr, N_next), dtype=np.uint8)

        for i, p_dict in enumerate(curr_pts):

            p_i = Point(p_dict['x_0'], p_dict['y_0'])

            for j, n_dict in enumerate(next_pts):

                p_j = Point(n_dict['x_0'], n_dict['y_0'])

                segment = LineString([p_i, p_j])

                if not segment.intersects(forbidden_zone):
                    layer[i, j] = 1

        mesh_layers.append(layer)

    return mesh_layers


def export_mesh_to_csv(mesh_layers, output_dir="output"):

    os.makedirs(output_dir, exist_ok=True)

    for d, layer in enumerate(mesh_layers):

        df_layer = pd.DataFrame(layer)

        path = os.path.join(output_dir, f"mesh_layer_{d}_to_{d+1}.csv")

        df_layer.to_csv(path, index=False)

    print("✔ Mesh exported to CSV successfully.")


def generate_individual_from_mesh(
        connectivity_mesh,
        points_by_dim,
        start_p,
        target_p,
        D_max,
        max_steps=1000
):

    # Start from ANY valid point in dim 0
    current_dim = 0
    current_pt = random.choice(points_by_dim[0])

    path_coords = [(current_pt['x_0'], current_pt['y_0'])]
    genes = [int(current_pt['local_id'])]
    dimensions_visited = [0]

    for _ in range(max_steps):

        if current_dim == D_max - 1:
            path_coords.append(target_p)
            return path_coords, genes, dimensions_visited

        layer = connectivity_mesh[current_dim]

        current_local_id = current_pt['local_id']

        N_next = layer.shape[1]

        valid_next_ids = [
            j for j in range(N_next)
            if layer[current_local_id, j] == 1
        ]

        if not valid_next_ids:
            return None, None, None

        next_local_id = random.choice(valid_next_ids)

        next_pt = points_by_dim[current_dim + 1][next_local_id]

        current_pt = next_pt
        current_dim += 1

        path_coords.append((current_pt['x_0'], current_pt['y_0']))
        genes.append(int(current_pt['local_id']))
        dimensions_visited.append(current_dim)

    return None, None, None


# def generate_individual_from_mesh(
#         connectivity_mesh,
#         dimension_points,
#         start_p,
#         target_p,
#         D_max,
#         points_per_dim,
#         max_steps=1000
# ):
#     """
#     Generate an individual based on the connectivity mesh.
#
#     Args:
#     - connectivity_mesh: A list of connectivity matrices for each dimension.
#                           Each matrix (layer) connects dimension d to d+1.
#     - dimension_points: A list of points for each dimension.
#     - start_p: Starting point coordinates (x, y).
#     - target_p: Target point coordinates (x, y).
#     - D_max: Number of dimensions.
#     - points_per_dim: Number of points per dimension.
#     - max_steps: Maximum steps to take (prevents infinite loop).
#
#     Returns:
#     - path_coords: List of coordinates of the path taken by the individual.
#     - genes: List of local IDs for the points on the path.
#     - dimensions_visited: List of dimension IDs visited by the individual.
#     """
#
#     # ---------------------------------------------------------
#     # 1️⃣ Initialize Start
#     # ---------------------------------------------------------
#     start_dim = 0
#     current_dim = start_dim
#     current_pt = None
#
#     # Find the closest start point in the first dimension
#     for pt in dimension_points[start_dim]:
#         if Point(pt['x_0'], pt['y_0']).distance(Point(start_p)) < 1e-6:
#             current_pt = pt
#             break
#
#     if current_pt is None:
#         return None, None, None
#
#     # Initialize path and visited coordinates
#     path_coords = [(current_pt['x_0'], current_pt['y_0'])]
#     genes = [int(current_pt['local_id'])]
#     dimensions_visited = [int(current_pt['dimension_id'])]
#
#     visited_coords = set(path_coords)
#
#     # ---------------------------------------------------------
#     # 2️⃣ Traverse Using Mesh Connectivity
#     # ---------------------------------------------------------
#     for step in range(max_steps):
#         if current_dim == D_max - 1:  # Final dimension, stop at target
#             path_coords.append(target_p)
#             genes.append(-1)  # Target doesn't have local ID
#             dimensions_visited.append(D_max)
#             return path_coords, genes, dimensions_visited
#
#         # Get the connectivity matrix for the current dimension
#         connectivity_layer = connectivity_mesh[current_dim]
#
#         # Get the local ID of the current point
#         current_local_id = current_pt['local_id']
#
#         # Look at the possible connections in the next dimension
#         next_dim = current_dim + 1
#         valid_moves = []
#
#         for next_local_id in range(points_per_dim):
#             if connectivity_layer[current_local_id, next_local_id] == 1:  # If connected
#                 next_pt = dimension_points[next_dim][next_local_id]
#                 if (next_pt['x_0'], next_pt['y_0']) not in visited_coords:
#                     valid_moves.append(next_pt)
#
#         # -----------------------------------------------------
#         # If no valid moves, return None (individual can't move forward)
#         # -----------------------------------------------------
#         if not valid_moves:
#             return None, None, None
#
#         # Randomly select the next point from valid moves
#         next_pt = random.choice(valid_moves)
#
#         # Update the current point and visited information
#         current_pt = next_pt
#         current_dim = next_pt['dimension_id']
#
#         path_coords.append((current_pt['x_0'], current_pt['y_0']))
#         genes.append(int(current_pt['local_id']))
#         dimensions_visited.append(int(current_pt['dimension_id']))
#         visited_coords.add((current_pt['x_0'], current_pt['y_0']))
#
#     return path_coords, genes, dimensions_visited


def generate_zone_based_constraints(gpkg_waypoint_path, gpkg_obstacles_path, D_max, min_wps_per_dim=10,
                                    output_dir="output"):
    """
    Optimized search space with dynamic dimension allocation.
    Constrains infill points to the hexagonal mission boundary.
    """
    # 1. Load Data
    gdf_wps = gpd.read_file(gpkg_waypoint_path)
    gdf_obs = gpd.read_file(gpkg_obstacles_path)


    # Generate the mission boundary (Hexagonal Wrap)
    mission_boundary = find_rotated_rectangular_boundary(gdf_obs)

    # The 5m buffer ensures the UAV doesn't scrape the walls
    forbidden_zone = gdf_obs.geometry.buffer(5.0).union_all()

    # 2. Identify Obstacle X-Clusters
    obs_intervals = []
    for _, row in gdf_obs.iterrows():
        minx, _, maxx, _ = row.geometry.bounds
        obs_intervals.append([minx, maxx])

    obs_intervals.sort()
    merged_zones = []
    if obs_intervals:
        curr_start, curr_end = obs_intervals[0]
        for next_start, next_end in obs_intervals[1:]:
            if next_start <= curr_end + 10:
                curr_end = max(curr_end, next_end)
            else:
                merged_zones.append((curr_start, curr_end))
                curr_start, curr_end = next_start, next_end
        merged_zones.append((curr_start, curr_end))

    # 3. Define Transit Gaps
    transit_gaps = []
    for i in range(len(merged_zones) - 1):
        transit_gaps.append((merged_zones[i][1], merged_zones[i + 1][0]))

    # 4. WISER DIMENSION ALLOCATION
    num_transits = len(transit_gaps)
    zone_dims = []
    for z_start, z_end in merged_zones:
        count = len(gdf_wps[(gdf_wps['x_0'] >= z_start) & (gdf_wps['x_0'] <= z_end)])
        ideal_dims = max(1, count // min_wps_per_dim)
        zone_dims.append(ideal_dims)

    total_requested = sum(zone_dims) + num_transits
    if total_requested > D_max:
        print(f"⚠ Scaling: {total_requested} -> {D_max}")
        scale_factor = (D_max - num_transits) / sum(zone_dims)
        zone_dims = [max(1, int(d * scale_factor)) for d in zone_dims]

    D_actual = sum(zone_dims) + num_transits

    # 5. Assign Waypoints and Generate Infill
    final_records = []
    current_dim_offset = 0

    # Vertical Scan Settings
    min_y, max_y = gdf_obs.total_bounds[1], gdf_obs.total_bounds[3]
    y_steps = np.linspace(min_y, max_y, 20)

    for i in range(len(merged_zones)):
        z_start, z_end = merged_zones[i]
        z_d_count = zone_dims[i]
        zone_wps = gdf_wps[(gdf_wps['x_0'] >= z_start) & (gdf_wps['x_0'] <= z_end)].copy()

        if not zone_wps.empty:
            sub_boundaries = np.quantile(zone_wps['x_0'], np.linspace(0, 1, z_d_count + 1))
            zone_wps['dimension_id'] = np.digitize(zone_wps['x_0'], sub_boundaries) - 1 + current_dim_offset
            zone_wps['dimension_id'] = zone_wps['dimension_id'].clip(current_dim_offset,
                                                                     current_dim_offset + z_d_count - 1)

            # A. Process Corner Waypoints
            for _, row in zone_wps.iterrows():
                p_0 = (row['x_0'], row['y_0'])
                p_m1 = (row['x_minus_1'], row['y_minus_1'])
                p_p1 = (row['x_plus_1'], row['y_plus_1'])
                p_parent = (row['parent_x'], row['parent_y'])

                s1 = 1 if get_side_of_line_determinant(p_m1, p_0, p_parent) <= 0 else 0
                s2 = 1 if get_side_of_line_determinant(p_0, p_p1, p_parent) <= 0 else 0

                final_records.append({
                    'x_0': row['x_0'], 'y_0': row['y_0'], 'safe_side_line_1': s1, 'safe_side_line_2': s2,
                    'x_m1': p_m1[0], 'y_m1': p_m1[1], 'x_p1': p_p1[0], 'y_p1': p_p1[1],
                    'is_corner': 1, 'dimension_id': int(row['dimension_id'])
                })

            # B. Process Infill for Maneuver Dimensions (Mission Boundary Aware)
            for d_idx in range(current_dim_offset, current_dim_offset + z_d_count):
                x_center = (sub_boundaries[d_idx - current_dim_offset] + sub_boundaries[
                    d_idx - current_dim_offset + 1]) / 2
                for y in y_steps:
                    pt = Point(x_center, y)
                    # Constraint: Must be INSIDE hexagonal hull AND OUTSIDE forbidden zones
                    if pt.within(mission_boundary) and not pt.within(forbidden_zone):
                        final_records.append({
                            'x_0': x_center, 'y_0': y, 'safe_side_line_1': 0, 'safe_side_line_2': 0,
                            'x_m1': 0, 'y_m1': 0, 'x_p1': 0, 'y_p1': 0,
                            'is_corner': 0, 'dimension_id': d_idx
                        })

        current_dim_offset += z_d_count

        # C. Process Infill for Transit Dimensions (Mission Boundary Aware)
        if i < len(transit_gaps):
            g_start, g_end = transit_gaps[i]
            x_mid = (g_start + g_end) / 2
            for y in y_steps:
                pt = Point(x_mid, y)
                if pt.within(mission_boundary) and not pt.within(forbidden_zone):
                    final_records.append({
                        'x_0': x_mid, 'y_0': y, 'safe_side_line_1': 0, 'safe_side_line_2': 0,
                        'x_m1': 0, 'y_m1': 0, 'x_p1': 0, 'y_p1': 0,
                        'is_corner': 0, 'dimension_id': current_dim_offset
                    })
            current_dim_offset += 1

    # 6. Finalization (Unchanged)
    df_final = pd.DataFrame(final_records)
    os.makedirs(output_dir, exist_ok=True)
    df_final.to_csv(os.path.join(output_dir, "fpga_dimensions_constraints.csv"), index=False)

    dimension_summary = []
    for d_id in range(D_actual):
        dim_pts = df_final[df_final['dimension_id'] == d_id]
        if not dim_pts.empty:
            dimension_summary.append({
                'dimension_id': d_id, 'x_start': dim_pts['x_0'].min(), 'x_end': dim_pts['x_0'].max(),
                'waypoint_count': len(dim_pts), 'is_transit': 1 if (dim_pts['is_corner'] == 0).all() else 0
            })
    df_summary = pd.DataFrame(dimension_summary)
    df_summary.to_csv(os.path.join(output_dir, "dimension_metadata.csv"), index=False)

    return df_final, df_summary, D_actual

def visualize_search_space_segmentation(intervals, zones, slices, x_min, x_max):
    """
    Visualizes the transformation of raw obstacle intervals into merged zones
    and finally into allocated D-slices.
    """
    fig, ax = plt.subplots(figsize=(15, 6))

    # 1. Plot Raw Intervals (Bottom Layer)
    for i, (s, e) in enumerate(intervals):
        ax.add_patch(
            patches.Rectangle((s, 1), e - s, 0.8, color='red', alpha=0.3, label='Raw Intervals' if i == 0 else ""))

    # 2. Plot Merged Zones (Middle Layer)
    for i, (s, e) in enumerate(zones):
        ax.add_patch(
            patches.Rectangle((s, 2), e - s, 0.8, color='darkred', alpha=0.6, label='Merged Zones' if i == 0 else ""))

    # 3. Plot Allocated Slices (Top Layer)
    curr_x = x_min
    for i, s in enumerate(slices):
        z_s, z_e = s['range']
        # Draw the main slice container
        color = 'orange' if s['type'] == 'obs' else 'skyblue'
        ax.add_patch(patches.Rectangle((z_s, 3), z_e - z_s, 0.8, color=color, alpha=0.4,
                                       edgecolor='black', label=f"{s['type'].capitalize()} Slice" if i < 2 else ""))

        # Draw the sub-dimension divisions (D-slices)
        dim_width = (z_e - z_s) / s['count']
        for d in range(s['count']):
            div_x = z_s + (d * dim_width)
            ax.vlines(div_x, 3, 3.8, colors='black', linestyles='--', lw=0.5)

        # Add text for dimension count
        ax.text((z_s + z_e) / 2, 3.9, f"D={s['count']}", ha='center', va='bottom', fontsize=9, fontweight='bold')

    # Formatting
    ax.set_ylim(0.5, 4.5)
    ax.set_xlim(x_min - 5, x_max + 5)
    ax.set_yticks([1.4, 2.4, 3.4])
    ax.set_yticklabels(['1. Raw Obstacles', '2. Merged Zones', '3. Allocated Slices'])
    ax.set_xlabel("Rotated X-Coordinate (meters)")
    ax.set_title("Search Space Segmentation Debugger", fontsize=14)

    # Add start/target lines
    ax.axvline(x_min, color='lime', linestyle='-', lw=2, label='Start (+2m)')
    ax.axvline(x_max, color='blue', linestyle='-', lw=2, label='Target (-2m)')

    ax.grid(axis='x', linestyle=':', alpha=0.6)
    ax.legend(loc='upper right', bbox_to_anchor=(1.15, 1))

    plt.tight_layout()
    plt.show()


def visualize_obstacle_density(intervals, slices, x_min, x_max):
    """
    Plots the number of concurrent obstacles at each X-coordinate to show
    congestion levels across the search space.
    """
    # 1. Create a fine-grained X-axis for sampling density
    # Sampling every 0.1m gives a smooth density curve
    x_steps = np.arange(x_min, x_max, 0.1)
    density = np.zeros_like(x_steps)

    # 2. Calculate overlap count for each point
    for i, x in enumerate(x_steps):
        # Count how many raw intervals contain this specific X
        count = sum(1 for s, e in intervals if s <= x <= e)
        density[i] = count

    fig, ax1 = plt.subplots(figsize=(15, 6))

    # 3. Plot the Density Curve (Primary Axis)
    ax1.fill_between(x_steps, density, color='red', alpha=0.2, label='Obstacle Overlap Count')
    ax1.plot(x_steps, density, color='red', lw=1.5, alpha=0.7)

    ax1.set_xlabel("Rotated X-Coordinate (meters)")
    ax1.set_ylabel("Number of Concurrent Obstacles", color='red')
    ax1.tick_params(axis='y', labelcolor='red')
    ax1.set_title("Obstacle Congestion & Dimension Allocation", fontsize=14)

    # 4. Overlay Slices for Context (Secondary Axis)
    # We use a secondary axis to show the Slice types and D-counts
    ax2 = ax1.twinx()
    for s in slices:
        z_s, z_e = s['range']
        color = 'orange' if s['type'] == 'obs' else 'skyblue'
        # Draw a bar at the bottom to show the slice regions
        ax2.axvspan(z_s, z_e, color=color, alpha=0.15)

        # Annotate the D-allocation count
        mid_x = (z_s + z_e) / 2
        ax2.text(mid_x, 0.05, f"D={s['count']}", ha='center', va='bottom',
                 fontsize=8, rotation=90, fontweight='bold', transform=ax2.get_xaxis_transform())

    ax2.set_yticks([])  # Hide secondary Y ticks as they are just for background color

    # 5. Boundary Markers
    ax1.axvline(x_min, color='lime', linestyle='--', label='Search Start')
    ax1.axvline(x_max, color='blue', linestyle='--', label='Search Target')

    ax1.grid(True, linestyle=':', alpha=0.5)
    ax1.legend(loc='upper left')

    plt.tight_layout()
    plt.show()


def visualize_point_density_2d(df_pts, gdf_obs, start_p, target_p, grid_res=50):
    """
    Visualizes the density of generated waypoints across the 2D search space.
    Higher intensity colors indicate higher point concentration.
    """
    fig, ax = plt.subplots(figsize=(16, 8))

    # 1. Plot Obstacles as the background layer
    gdf_obs.plot(ax=ax, color='lightgrey', edgecolor='grey', alpha=0.5, label="Obstacles")

    # 2. Generate the 2D Density Map (Hexbin is better for point density than scatter)
    # C=None means we are counting point frequency in each 'bin'
    hb = ax.hexbin(df_pts['x_0'], df_pts['y_0'], gridsize=grid_res,
                   cmap='YlOrRd', mincnt=1, alpha=0.8)

    cb = fig.colorbar(hb, ax=ax)
    cb.set_label('Point Concentration (Total Count)')

    # 3. Mark Start and Target
    ax.scatter(start_p[0], start_p[1], color='lime', s=100, label='Start', edgecolor='black', zorder=5)
    ax.scatter(target_p[0], target_p[1], color='blue', s=100, label='Target', edgecolor='black', zorder=5)

    # 4. Annotate Corner vs Infill (Optional check)
    # We plot corner points specifically to see where the logic "bunched" them
    corners = df_pts[df_pts['is_corner'] == 1]
    ax.scatter(corners['x_0'], corners['y_0'], color='cyan', s=10, alpha=0.6, label='Corner Waypoints')

    # Formatting
    ax.set_title("2D Waypoint Density Map: Search Space Connectivity", fontsize=15)
    ax.set_xlabel("Rotated X-Coordinate (m)")
    ax.set_ylabel("Rotated Y-Coordinate (m)")
    ax.legend(loc='upper right')
    ax.grid(True, linestyle='--', alpha=0.3)

    plt.tight_layout()
    plt.show()


def sharpen_obstacle_corners(gdf_round, output_dir="output", tolerance=2.0):
    """
    Simplifies rounded geometries into sharp corners.
    Generates filename automatically and returns the sharpened GeoDataFrame.
    """
    # 1. Create a copy to avoid modifying the original GDF in-place
    gdf_sharp = gdf_round.copy()

    # 2. Simplification logic (Douglas-Peucker algorithm)
    # This collapses arcs into straight lines, effectively "sharpening" corners.
    gdf_sharp['geometry'] = gdf_sharp['geometry'].simplify(tolerance, preserve_topology=True)

    # 3. Clean up invalid geometries
    gdf_sharp = gdf_sharp[gdf_sharp.is_valid & ~gdf_sharp.is_empty]

    # 4. Dynamic Filename Generation
    # We look for 'rotation_angle_deg' if it's in a metadata column, or just use a generic name
    filename = "mission_space_sharp_corners.gpkg"

    # Check if we can extract an angle to match your naming convention
    # If your GDF has an attribute column or if you pass it, you can refine this.
    output_path = os.path.join(output_dir, filename)

    # 5. Save and Return
    os.makedirs(output_dir, exist_ok=True)
    gdf_sharp.to_file(output_path, driver="GPKG")

    print(f"✔ Sharpened geometries saved to: {output_path}")

    return gdf_sharp


def visualize_point_count_per_dim(df_pts, D_max):
    """
    Shows a bar chart of the total points (Corners + Infill) per X-dimension.
    """
    # Count points grouped by dimension_id
    counts = df_pts.groupby('dimension_id').size()

    plt.figure(figsize=(15, 5))
    plt.bar(counts.index, counts.values, color='teal', alpha=0.7, edgecolor='black')

    plt.title(f"Total Waypoint Distribution across {D_max} Dimensions")
    plt.xlabel("Dimension ID (X-Axis Progress)")
    plt.ylabel("Total Point Count (Corners + Infill)")
    plt.grid(axis='y', linestyle=':', alpha=0.7)
    plt.xticks(np.arange(0, D_max, step=max(1, D_max // 20)))

    plt.show()


