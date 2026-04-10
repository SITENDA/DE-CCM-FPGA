import random

import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
import geopandas as gpd
import os

from waypoints_and_regions import get_side_of_line_determinant

def visualize_dimensions(constraints_csv, metadata_csv, obstacles_gpkg, start_p, target_p, output_dir="output"):
    """
    Plots obstacles, waypoints by dimension, vertical partition lines,
    mission endpoints, and the ideal Euclidean path.
    """
    # 1. Load Data
    df_waypoints = pd.read_csv(constraints_csv)
    df_metadata = pd.read_csv(metadata_csv)
    gdf_obstacles = gpd.read_file(obstacles_gpkg)

    D_count = len(df_metadata)
    total_wps = len(df_waypoints)

    fig, ax = plt.subplots(figsize=(14, 8))

    # 2. Plot Original Obstacles
    gdf_obstacles.plot(ax=ax, color='lightgray', edgecolor='gray', alpha=0.5, label='Obstacles')

    # 3. Plot Vertical Boundary Lines
    all_boundaries = sorted(list(df_metadata['x_start']) + [df_metadata['x_end'].iloc[-1]])
    for i, x_line in enumerate(all_boundaries):
        ax.axvline(x=x_line, color='red', linestyle='--', linewidth=1, alpha=0.3)
        if i < len(all_boundaries) - 1:
            mid_x = (all_boundaries[i] + all_boundaries[i + 1]) / 2
            y_top = ax.get_ylim()[1]
            ax.text(mid_x, y_top, f"D{i}", color='red',
                    ha='center', va='bottom', fontweight='bold', fontsize=9)

    # 4. Plot Waypoints
    scatter = ax.scatter(df_waypoints['x_0'], df_waypoints['y_0'],
                         c=df_waypoints['dimension_id'], cmap='viridis',
                         s=15, zorder=5, label='Waypoints')

    # 5. NEW: Plot Euclidean Path (Start to Target)
    # We unpack the x and y coordinates from our point tuples
    ax.plot([start_p[0], target_p[0]], [start_p[1], target_p[1]],
            color='black', linestyle=':', linewidth=1.5, alpha=0.8,
            zorder=8, label='Euclidean Route')

    # 6. Add START and TARGET points
    ax.scatter(*start_p, color='lime', marker='P', s=250, label='START',
               edgecolor='black', zorder=10)
    ax.scatter(*target_p, color='red', marker='X', s=250, label='TARGET',
               edgecolor='black', zorder=10)

    # 7. Formatting
    cbar = plt.colorbar(scatter, ax=ax)
    cbar.set_label('Dimension ID (FPGA Search Groups)')

    ax.set_title(f"Search Space Partitioning: {D_count} Dimensions | Total Waypoints: {total_wps}")
    ax.set_xlabel("X Coordinate (meters)")
    ax.set_ylabel("Y Coordinate (meters)")

    # Adjust Zoom
    x_buf = (df_waypoints['x_0'].max() - df_waypoints['x_0'].min()) * 0.05
    ax.set_xlim(df_waypoints['x_0'].min() - x_buf, df_waypoints['x_0'].max() + x_buf)

    plt.grid(True, which='both', linestyle=':', alpha=0.5)
    ax.legend(loc='upper right')

    # 8. Save
    os.makedirs(output_dir, exist_ok=True)
    descriptive_name = f"partitioning_D{D_count}_WP{total_wps}_verification.png"
    plt.savefig(os.path.join(output_dir, descriptive_name), dpi=300, bbox_inches='tight')
    print(f"✔ Verification plot saved as: {descriptive_name}")

    plt.show()



def generate_and_visualize_population(constraints_csv, metadata_csv, obstacles_gpkg, start_p, target_p, pop_size=5):
    """
    Generates individuals by selecting one waypoint per dimension.
    Enforces safe-side constraints only if the previous waypoint is an obstacle corner.
    """
    # 1. Load Data
    df_wps = pd.read_csv(constraints_csv)
    df_meta = pd.read_csv(metadata_csv)
    gdf_obs = gpd.read_file(obstacles_gpkg)
    D = len(df_meta)

    population = []

    print(f"--- Generating {pop_size} Individuals with Hybrid Constraints ---")

    for p_idx in range(pop_size):
        path = [start_p]

        # Pick first waypoint in D0
        d0_options = df_wps[df_wps['dimension_id'] == 0]
        current_wp_row = d0_options.sample(n=1).iloc[0]
        path.append((current_wp_row['x_0'], current_wp_row['y_0']))

        success = True
        for d in range(1, D):
            next_dim_options = df_wps[df_wps['dimension_id'] == d].to_dict('records')
            random.shuffle(next_dim_options)

            found_valid = False
            for candidate in next_dim_options:
                # If current point is NOT a corner, any next point is valid
                if current_wp_row['is_corner'] == 0:
                    found_valid = True
                else:
                    # Current point IS a corner; perform the hardware-logic check
                    p_curr = (current_wp_row['x_0'], current_wp_row['y_0'])
                    p_m1 = (current_wp_row['x_m1'], current_wp_row['y_m1'])
                    p_p1 = (current_wp_row['x_p1'], current_wp_row['y_p1'])
                    p_test = (candidate['x_0'], candidate['y_0'])

                    target_s1 = current_wp_row['safe_side_line_1']
                    target_s2 = current_wp_row['safe_side_line_2']

                    det1 = get_side_of_line_determinant(p_m1, p_curr, p_test)
                    det2 = get_side_of_line_determinant(p_curr, p_p1, p_test)

                    test_s1 = 1 if det1 <= 0 else 0
                    test_s2 = 1 if det2 <= 0 else 0

                    # Safe if NOT (Violation1 AND Violation2)
                    if not ((test_s1 != target_s1) and (test_s2 != target_s2)):
                        found_valid = True

                if found_valid:
                    path.append((candidate['x_0'], candidate['y_0']))
                    current_wp_row = pd.Series(candidate)
                    break

            if not found_valid:
                print(f"Warning: Indiv {p_idx} blocked at Dim {d}. Resampling...")
                success = False
                break

        if success:
            path.append(target_p)
            population.append(path)

    # 3. Visualization
    fig, ax = plt.subplots(figsize=(14, 8))
    gdf_obs.plot(ax=ax, color='lightgray', edgecolor='gray', alpha=0.4, label='Obstacles')

    colors = plt.cm.plasma(np.linspace(0, 1, len(population)))
    for i, p in enumerate(population):
        px, py = zip(*p)
        ax.plot(px, py, marker='o', markersize=3, linewidth=1.5, color=colors[i], alpha=0.8)

    ax.scatter(*start_p, color='green', marker='P', s=200, label='START', zorder=10)
    ax.scatter(*target_p, color='red', marker='X', s=200, label='TARGET', zorder=10)

    ax.set_title(f"Refactored Hybrid Population: {len(population)} Valid Paths")
    ax.legend(loc='upper right')
    plt.savefig("output/hybrid_population_verification.png", dpi=300)
    plt.show()

    return population


def visualize_infill_search_space(constraints_csv, metadata_csv, rotated_obstacles_gpkg, start_p, target_p,
                                  output_dir="output"):
    """
    Visualizes the rotated search space showing only infill waypoints,
    dimension boundaries, and the horizontal mission axis.
    """
    # 1. Load Data
    df_waypoints = pd.read_csv(constraints_csv)
    df_metadata = pd.read_csv(metadata_csv)
    gdf_obstacles = gpd.read_file(rotated_obstacles_gpkg)

    D_count = len(df_metadata)
    total_wps = len(df_waypoints)

    fig, ax = plt.subplots(figsize=(15, 8))

    # 2. Plot Rotated Obstacles
    # We use a distinct color to show these are the processed/rotated versions
    gdf_obstacles.plot(ax=ax, color='lightgray', edgecolor='darkgray', alpha=0.6, label='Rotated Obstacles')

    # 3. Plot Dimension Boundaries (Vertical Strips)
    # Since it's rotated, x_start and x_end are strictly increasing
    all_x_lines = sorted(list(df_metadata['x_start']) + [df_metadata['x_end'].iloc[-1]])

    for i, x_line in enumerate(all_x_lines):
        ax.axvline(x=x_line, color='teal', linestyle='--', linewidth=0.8, alpha=0.4)

        # Label Dimensions at the top
        if i < len(all_x_lines) - 1:
            mid_x = (all_x_lines[i] + all_x_lines[i + 1]) / 2
            # Dynamic Y-positioning for labels
            y_max = ax.get_ylim()[1]
            ax.text(mid_x, y_max, f"D{i}", color='teal', ha='center',
                    va='bottom', fontsize=8, fontweight='bold', alpha=0.7)

    # 4. Plot Infill Waypoints
    # Color-coded by dimension to see the "striping" effect
    scatter = ax.scatter(df_waypoints['x_0'], df_waypoints['y_0'],
                         c=df_waypoints['dimension_id'], cmap='turbo',
                         s=8, alpha=0.6, zorder=5, label='Infill Waypoints')

    # 5. Plot the Mission Axis (Horizontal Euclidean Path)
    # In a perfect rotation, this line will be perfectly flat
    ax.plot([start_p[0], target_p[0]], [start_p[1], target_p[1]],
            color='black', linestyle=':', linewidth=2, alpha=0.9,
            zorder=8, label='Aligned Mission Axis')

    # 6. Add START and TARGET points
    ax.scatter(*start_p, color='lime', marker='P', s=250, label='START',
               edgecolor='black', zorder=10)
    ax.scatter(*target_p, color='red', marker='X', s=250, label='TARGET',
               edgecolor='black', zorder=10)

    # 7. Formatting
    cbar = plt.colorbar(scatter, ax=ax, pad=0.01)
    cbar.set_label('Dimension ID')

    ax.set_title(f"Rotated Infill Search Space: {D_count} Dimensions | {total_wps} Potential Points", fontsize=14)
    ax.set_xlabel("Rotated X Coordinate (meters)")
    ax.set_ylabel("Rotated Y Coordinate (meters)")

    # Adjust view to focus on the mission area
    x_min, x_max = df_waypoints['x_0'].min(), df_waypoints['x_0'].max()
    x_buf = (x_max - x_min) * 0.05
    ax.set_xlim(x_min - x_buf, x_max + x_buf)

    plt.grid(True, which='both', linestyle=':', alpha=0.3)
    ax.legend(loc='lower right', fontsize='small', framealpha=0.9)

    # 8. Save
    os.makedirs(output_dir, exist_ok=True)
    save_filename = f"infill_verification_D{D_count}_rotated.png"
    save_path = os.path.join(output_dir, save_filename)
    plt.savefig(save_path, dpi=300, bbox_inches='tight')

    print(f"✔ Infill visualization saved as: {save_filename}")
    plt.show()


def main():
    # File Paths
    mission_space_rotated_path = "output/mission_space_rotated_rot_12_deg.gpkg"
    constraints_path = "output/fpga_dimensions_constraints.csv"
    metadata_path = "output/dimension_metadata.csv"

    # USE THE ROTATED COORDINATES HERE
    # Start usually remains the same if it was the origin of rotation
    start = (13369600.00, 4300600.00)

    # Target MUST use the Y-value of the start to be horizontal
    # and the new X-value calculated during the rotation process
    target = (13372463.56, 4300600.00)

    # 1. Run Search Space Partitioning Verification
    print("Step 1: Visualizing Dimension Partitions...")
    # visualize_dimensions(constraints_path, metadata_path, mission_space_rotated_path, start, target)
    # Use the rotated coordinates from your previous step
    start_rot = (13369600.00, 4300600.00)
    target_rot = (13372463.56, 4300600.00)

    visualize_infill_search_space(
        constraints_csv="output/infill_constraints_D40_rotated.csv",
        metadata_csv="output/infill_metadata_D40_rotated.csv",
        rotated_obstacles_gpkg="output/mission_space_rotated_rot_12_deg.gpkg",
        start_p=start_rot,
        target_p=target_rot
    )

    # 2. Generate and Visualize a test population
    print("\nStep 2: Initializing Random Population...")
    generate_and_visualize_population(
        constraints_path,
        metadata_path,
        mission_space_rotated_path,
        start,
        target,
        pop_size=3
    )

if __name__ == "__main__":
    main()