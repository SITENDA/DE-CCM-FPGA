##  obstacles/waypoints_and_regions.py

import os

import geopandas as gpd
import numpy as np
import pandas as pd
from shapely import Point, Polygon, LineString, MultiPolygon

from find_boundary_points import find_rotated_rectangular_boundary


def generate_corner_waypoints(gdf_all, distance_from_obstacle=1.0):
    """
    Generates exactly one waypoint per geometric corner for all obstacles.
    Standardized with verification logic to prevent redundant points.
    """
    waypoint_list = []

    for geometry in gdf_all.geometry:
        # 1. Simplify to remove redundant collinear points and small artifacts
        # This mirrors the verification logic precisely
        clean_geom = geometry.simplify(0.01, preserve_topology=True)

        # Handle MultiPolygons by iterating through sub-polygons
        polys = list(clean_geom.geoms) if isinstance(clean_geom, MultiPolygon) else [clean_geom]

        for p in polys:
            if not isinstance(p, Polygon):
                continue

            coords = list(p.exterior.coords)
            # 2. Extract unique vertices only (remove the Shapely 'closing' point)
            if len(coords) > 1 and coords[0] == coords[-1]:
                unique_coords = coords[:-1]
            else:
                unique_coords = coords

            n = len(unique_coords)
            for i in range(n):
                prev_p = np.array(unique_coords[i - 1])
                curr_p = np.array(unique_coords[i])
                next_p = np.array(unique_coords[(i + 1) % n])

                # 3. Vector Calculation
                v1 = prev_p - curr_p
                v2 = next_p - curr_p

                # Safety check for zero-length edges
                norm1 = np.linalg.norm(v1)
                norm2 = np.linalg.norm(v2)
                if norm1 < 1e-7 or norm2 < 1e-7:
                    continue

                v1_u = v1 / norm1
                v2_u = v2 / norm2

                # 4. Bisector Calculation
                bisector = v1_u + v2_u
                if np.linalg.norm(bisector) < 1e-9:
                    # Collinear handling: 90-degree rotation of the edge vector
                    bisector = np.array([-v1_u[1], v1_u[0]])
                else:
                    bisector = bisector / np.linalg.norm(bisector)

                # 5. Boundary Orientation Check (Inward vs Outward)
                test_point = Point(curr_p + bisector * 0.1)
                if p.contains(test_point):
                    bisector = -bisector

                # 6. Generate Waypoint
                final_waypoint = Point(curr_p + bisector * distance_from_obstacle)
                waypoint_list.append(final_waypoint)

    # Return as a GeoDataFrame for visualization and further processing
    gdf_waypoints = gpd.GeoDataFrame(geometry=waypoint_list, crs=gdf_all.crs)

    print(f"✔ Successfully generated {len(gdf_waypoints)} unique waypoints.")
    return gdf_waypoints

def generate_detailed_waypoints(gdf_all, distance_from_obstacle=1.0, output_dir="output"):
    """
    Generates high-quality waypoints.
    - Points: 1 waypoint (+1m X).
    - Lines/Polygons: 1 waypoint per distinct corner using angle bisectors.
    """
    waypoint_records = []
    obstacle_counter = 0

    for geometry in gdf_all.geometry:
        # 1. Handle Point Obstacles simply
        if isinstance(geometry, Point):
            curr_p = np.array([geometry.x, geometry.y])
            wp = curr_p + np.array([1.0, 0.0])  # 1m to the right
            waypoint_records.append({
                'geometry': Point(wp[0], wp[1]),
                'obstacle_id': obstacle_counter,
                'x_0': wp[0], 'y_0': wp[1],
                'x_minus_1': wp[0], 'y_minus_1': wp[1],  # Self-referencing for points
                'x_plus_1': wp[0], 'y_plus_1': wp[1],
                'parent_x': curr_p[0], 'parent_y': curr_p[1]
            })
            obstacle_counter += 1
            continue

        # 2. Handle Linear/Area Obstacles
        # Simplify to remove redundant points closer than 0.05m
        clean_geom = geometry.simplify(0.05, preserve_topology=True)

        # Determine coordinates based on type
        if isinstance(clean_geom, Polygon):
            coords = list(clean_geom.exterior.coords)
            if coords[0] == coords[-1]: coords = coords[:-1]
            is_closed = True
        elif isinstance(clean_geom, LineString):
            coords = list(clean_geom.coords)
            is_closed = False
        else:
            continue

        unique_coords = [np.array(c) for c in coords]
        n = len(unique_coords)
        temp_waypoints = []

        for i in range(n):
            curr_p = unique_coords[i]

            # For LineStrings, endpoints don't have a 'prev' or 'next' to form a bisector
            if not is_closed and (i == 0 or i == n - 1):
                # Offset endpoints outward along the line direction
                if i == 0:
                    direction = unique_coords[i] - unique_coords[i + 1]
                else:
                    direction = unique_coords[i] - unique_coords[i - 1]

                norm = np.linalg.norm(direction)
                if norm > 1e-7:
                    unit_dir = direction / norm
                    wp = curr_p + unit_dir * distance_from_obstacle
                else:
                    wp = curr_p + np.array([1.0, 0.0])
            else:
                # Bisector Logic for Corners
                prev_p = unique_coords[i - 1]
                next_p = unique_coords[(i + 1) % n]

                v1, v2 = prev_p - curr_p, next_p - curr_p
                n1, n2 = np.linalg.norm(v1), np.linalg.norm(v2)

                if n1 < 1e-7 or n2 < 1e-7: continue

                v1_u, v2_u = v1 / n1, v2 / n2
                bisector = v1_u + v2_u

                # Handle straight lines (180 deg corners)
                if np.linalg.norm(bisector) < 1e-9:
                    bisector = np.array([-v1_u[1], v1_u[0]])
                else:
                    bisector = bisector / np.linalg.norm(bisector)

                # Ensure bisector points OUTSIDE the obstacle
                test_pt = Point(curr_p + bisector * 0.1)
                if geometry.contains(test_pt):
                    bisector = -bisector

                wp = curr_p + bisector * distance_from_obstacle

            temp_waypoints.append((wp, curr_p))

        # 3. Connectivity Linkage
        num_wps = len(temp_waypoints)
        for i in range(num_wps):
            w_curr, corner_curr = temp_waypoints[i]
            # Handle non-closed lines for connectivity
            idx_prev = i - 1 if (is_closed or i > 0) else i
            idx_next = (i + 1) % num_wps if (is_closed or i < num_wps - 1) else i

            w_prev, _ = temp_waypoints[idx_prev]
            w_next, _ = temp_waypoints[idx_next]

            waypoint_records.append({
                'geometry': Point(w_curr[0], w_curr[1]),
                'obstacle_id': obstacle_counter,
                'x_0': w_curr[0], 'y_0': w_curr[1],
                'x_minus_1': w_prev[0], 'y_minus_1': w_prev[1],
                'x_plus_1': w_next[0], 'y_plus_1': w_next[1],
                'parent_x': corner_curr[0], 'parent_y': corner_curr[1]
            })

        obstacle_counter += 1

    # ... (Rest of function for saving and returning)
    # Create GeoDataFrame
    gdf_waypoints = gpd.GeoDataFrame(waypoint_records, crs=gdf_all.crs)

    # Save outputs
    os.makedirs(output_dir, exist_ok=True)
    csv_path = os.path.join(output_dir, "waypoints_data.csv")
    gpkg_path = os.path.join(output_dir, "waypoints_with_connectivity.gpkg")

    gdf_waypoints.to_file(gpkg_path, driver="GPKG")
    gdf_waypoints.drop(columns='geometry').to_csv(csv_path, index=False)

    print(f"✔ Generated {len(gdf_waypoints)} waypoints for {obstacle_counter} obstacles.")
    print(f"✔ Data saved to {csv_path}")

    return gdf_waypoints

def verify_waypoints_for_single_polygon(poly, distance_from_obstacle=1.0):
    """
    Generates exactly one waypoint per simplified corner.
    """
    # 1. Simplify the polygon to remove redundant collinear points
    # This ensures that a straight wall with 5 points is treated as 1 edge.
    poly = poly.simplify(0.01, preserve_topology=True)

    if poly.geom_type == 'MultiPolygon':
        poly = list(poly.geoms)[0]

    coords = list(poly.exterior.coords)
    # Shapely polygons always repeat the first point at the end to 'close' it.
    # We remove it to get the unique vertices.
    if coords[0] == coords[-1]:
        unique_coords = coords[:-1]
    else:
        unique_coords = coords

    num_original_corners = len(unique_coords)
    waypoint_coords = []

    n = num_original_corners
    for i in range(n):
        prev_p = np.array(unique_coords[i - 1])
        curr_p = np.array(unique_coords[i])
        next_p = np.array(unique_coords[(i + 1) % n])

        # Direction vectors
        v1 = prev_p - curr_p
        v2 = next_p - curr_p

        # Standardize vectors to unit length
        v1_u = v1 / np.linalg.norm(v1)
        v2_u = v2 / np.linalg.norm(v2)

        # Bisector calculation
        bisector = v1_u + v2_u

        # If the points are perfectly collinear, the bisector is 0.
        # We handle this by finding the perpendicular vector.
        if np.linalg.norm(bisector) < 1e-9:
            bisector = np.array([-v1_u[1], v1_u[0]])
        else:
            bisector = bisector / np.linalg.norm(bisector)

        # Outward check: Move a tiny bit along the bisector
        test_point = Point(curr_p + bisector * 0.1)
        if poly.contains(test_point):
            bisector = -bisector

        # Create exactly one waypoint 1 meter away
        wp = curr_p + bisector * distance_from_obstacle
        waypoint_coords.append(tuple(wp))

    # Log the verification results
    print("-" * 30)
    print(f"Polygon Verification Metrics:")
    print(f"Original Corners: {num_original_corners}")
    print(f"Generated Waypoints: {len(waypoint_coords)}")
    print("-" * 30)

    return Polygon(waypoint_coords), num_original_corners, len(waypoint_coords)

def get_side_of_line_determinant(p_start, p_end, p_test):
    """
    Hardware-friendly check to determine which side of a directed line
    a test point lies on using the Cross Product.

    :param p_start: Tuple (x1, y1) - Start of the obstacle edge
    :param p_end:   Tuple (x2, y2) - End of the obstacle edge
    :param p_test:  Tuple (xp, yp) - The point we are checking (Parent corner)
    :return: int (1 for Left, -1 for Right, 0 for Collinear)
    """
    x1, y1 = p_start
    x2, y2 = p_end
    xp, yp = p_test

    # Standard Cross Product formula: (x2 - x1)(yp - y1) - (y2 - y1)(xp - x1)
    # On FPGA, these subtractions and multiplications happen in parallel DSP slices.
    determinant = (x2 - x1) * (yp - y1) - (y2 - y1) * (xp - x1)

    if determinant > 1e-9:
        return 1  # Left side
    elif determinant < -1e-9:
        return -1  # Right side
    else:
        return 0  # Collinear (on the line)

def divide_search_space_into_dimensions(constraints_csv, D, output_dir="output"):
    """
    Divides the search space into D dimensions based on waypoint density.
    Assigns each waypoint to a dimension_id [0 to D-1].
    """
    # 1. Load data
    df = pd.read_csv(constraints_csv)

    # Sort waypoints by X to ensure chronological progression from Left to Right
    df = df.sort_values(by='x_0').reset_index(drop=True)

    # 2. Define the 'Active' Waypoint Range
    x_min_wp = df['x_0'].min()
    x_max_wp = df['x_0'].max()

    # 3. Calculate Quantile Boundaries
    # This creates D+1 boundary lines that ensure equal number of points per slice
    boundaries = np.quantile(df['x_0'], np.linspace(0, 1, D + 1))

    # 4. Assign Dimension IDs
    # Using np.digitize to bin the x_0 coordinates into the calculated boundaries
    # We subtract 1 to make the index 0-based [0 to D-1]
    df['dimension_id'] = np.digitize(df['x_0'], boundaries) - 1

    # Edge case: digitized values can occasionally hit D if x_0 == max, so we clip
    df['dimension_id'] = df['dimension_id'].clip(0, D - 1)

    # 5. Define Vertical Divisions for FPGA logic
    # We create a summary of the x-ranges for each dimension
    dimension_summary = []
    for i in range(D):
        dim_points = df[df['dimension_id'] == i]
        dimension_summary.append({
            'dimension_id': i,
            'x_start': boundaries[i],
            'x_end': boundaries[i + 1],
            'waypoint_count': len(dim_points)
        })

    df_summary = pd.DataFrame(dimension_summary)

    # 6. Save Outputs
    os.makedirs(output_dir, exist_ok=True)

    # Main constraints file now includes dimension_id
    output_csv = os.path.join(output_dir, "fpga_dimensions_constraints.csv")
    df.to_csv(output_csv, index=False)

    # Metadata file for FPGA initialization (DDR memory offsets)
    summary_csv = os.path.join(output_dir, "dimension_metadata.csv")
    df_summary.to_csv(summary_csv, index=False)

    print(f"✔ Search space divided into {D} dimensions.")
    print(f"✔ Dimension boundaries range from X={x_min_wp:.2f} to X={x_max_wp:.2f}")
    print(f"✔ Each dimension contains ~{len(df) // D} waypoints.")

    return df, df_summary
