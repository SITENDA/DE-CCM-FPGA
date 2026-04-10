import os

from matplotlib import pyplot as plt
from shapely import Polygon, LineString, Point
import geopandas as gpd

from find_boundary_points import find_rotated_rectangular_boundary
from clean_and_merge import remove_fully_contained_obstacles, clean_and_merge_obstacles
from generate_constraints import generate_zone_based_constraints
from refine_obstacles import MAX_LENGTH
from waypoints_and_regions import verify_waypoints_for_single_polygon, generate_detailed_waypoints

def visualize_verification(gdf_all, start_p, target_p, index=0, distance_from_obstacle=2.0, output_dir="output"):
    """
    Plots a specific polygon, its waypoints, and the mission Start/Target
    with the Euclidean path.
    """
    if gdf_all.empty:
        print("⚠️ GeoDataFrame is empty. Nothing to plot.")
        return

    os.makedirs(output_dir, exist_ok=True)

    # Generate waypoint polygon for the specific index
    original_poly = gdf_all.iloc[index].geometry
    waypoint_poly, orig_count, wp_count = verify_waypoints_for_single_polygon(
        original_poly, distance_from_obstacle=distance_from_obstacle
    )

    fig, ax = plt.subplots(figsize=(12, 10))

    # 1. Plot Original Obstacle
    x_orig, y_orig = original_poly.exterior.xy
    ax.fill(x_orig, y_orig, alpha=0.3, fc='red', ec='black', lw=2,
            label=f'Obstacle Polygon (Index {index})')

    # 2. Plot Waypoint Boundary (The 'Halo')
    x_wp, y_wp = waypoint_poly.exterior.xy
    ax.plot(x_wp, y_wp, color='blue', ls='--', lw=1.5,
            label=f'Waypoint Boundary ({distance_from_obstacle}m offset)')

    # 3. Plot Individual Waypoint Nodes
    ax.scatter(x_wp[:-1], y_wp[:-1], color='blue', s=70, edgecolors='white', zorder=5)

    # 4. Plot START and TARGET
    ax.scatter(*start_p, color='lime', marker='P', s=200, label='START', edgecolor='black', zorder=10)
    ax.scatter(*target_p, color='orange', marker='X', s=200, label='TARGET', edgecolor='black', zorder=10)

    # 5. Plot Euclidean Path (Dotted line from Start to Target)
    ax.plot([start_p[0], target_p[0]], [start_p[1], target_p[1]],
            color='black', linestyle=':', linewidth=2, alpha=0.7, label='Euclidean Path')

    # Annotate Waypoints
    for i, (xi, yi) in enumerate(zip(x_wp[:-1], y_wp[:-1])):
        ax.annotate(f"WP{i}", (xi, yi), textcoords="offset points",
                    xytext=(0, 10), ha='center', fontsize=9, color='blue', weight='bold')

    # Formatting
    ax.set_aspect('equal')
    ax.set_title(f"Verification with Mission Endpoints\nOffset: {distance_from_obstacle}m", fontsize=12)
    ax.set_xlabel("X Coordinate (m)")
    ax.set_ylabel("Y Coordinate (m)")
    ax.legend(loc='upper right')
    ax.grid(True, linestyle=':', alpha=0.6)

    # Save
    filename = f"verification_mission_endpoints_poly_{index}.png"
    plt.savefig(os.path.join(output_dir, filename), dpi=300, bbox_inches='tight')
    print(f"✔ Verification plot saved to: {output_dir}/{filename}")

    plt.show()
# --- Usage in your Main ---
# visualize_verification(gdf_all, index=0, distance_from_obstacle=1.0)


# --------------------------------------------------
# Function to visualize raw obstacles with descriptive labels
# --------------------------------------------------
def visualize_raw_obstacles(gdf_all, output_dir="output", max_length=MAX_LENGTH):
    # Check if the data contains the expected geometry column
    if "geometry" not in gdf_all.columns:
        print("⚠️ No geometry column found in the GeoPackage file!")
        return

    fig, ax = plt.subplots(figsize=(10, 10))

    # Loop through each obstacle and plot the geometry
    for geometry in gdf_all['geometry']:
        if isinstance(geometry, Polygon):
            # Plot polygon obstacles using actual geometry (not just bounding box)
            x, y = geometry.exterior.xy  # Get the coordinates of the polygon's exterior
            ax.fill(x, y, color='red', alpha=0.5, label='Polygon Obstacles')

        elif isinstance(geometry, LineString):
            # Plot line obstacles
            x, y = geometry.xy  # Get the coordinates of the LineString
            ax.plot(x, y, color='blue', lw=2, label='LineString Obstacles')

        elif isinstance(geometry, Point):
            # Plot point obstacles
            ax.plot(geometry.x, geometry.y, 'ko', markersize=8, label='Point Obstacles')

    # Calculate the size of the search space (bounding box)
    min_x = min([ob.bounds[0] for ob in gdf_all['geometry']])
    max_x = max([ob.bounds[2] for ob in gdf_all['geometry']])
    min_y = min([ob.bounds[1] for ob in gdf_all['geometry']])
    max_y = max([ob.bounds[3] for ob in gdf_all['geometry']])

    width = max_x - min_x
    height = max_y - min_y

    # Add scale bar for width
    scale_bar_length = max_length  # This is the scale bar length (max length used for refinement)
    ax.plot([min_x, min_x + scale_bar_length], [min_y, min_y], color='black', lw=3, label=f"{scale_bar_length} meters")
    ax.text(min_x + scale_bar_length / 2, min_y - 2, f"{scale_bar_length} m", ha='center', va='top', fontsize=12)

    # Set the labels and title with the dimensions of the search space
    ax.set_xlabel('X Coordinate')
    ax.set_ylabel('Y Coordinate')
    ax.set_title(f'Raw Obstacle Regions\nSearch Space: {width:.2f} m (Width) x {height:.2f} m (Height)')

    # Apply equal aspect ratio
    plt.gca().set_aspect('equal', adjustable='box')

    # Save the plot with a descriptive name that includes MAX_LENGTH
    os.makedirs(output_dir, exist_ok=True)
    figure_filename = os.path.join(output_dir, f"raw_obstacles_with_metrics_{len(gdf_all)}_obstacles_{max_length}m_unit_square.png")
    plt.savefig(figure_filename, dpi=300, bbox_inches='tight')
    print(f"✔ Saved figure to {figure_filename}")

    # Show the plot
    plt.show()


def visualize_raw_with_tight_boundary(gdf_all, start_p, target_p, output_dir="output", max_length=MAX_LENGTH):
    """
    Plots the entire mission theater: raw obstacles, the hexagonal search boundary,
    and the mission's Euclidean start-to-target path.
    """
    fig, ax = plt.subplots(figsize=(12, 12))

    # 1. Plot the Raw Geometries
    gdf_all.plot(ax=ax, color='red', alpha=0.5, edgecolor='darkred', label='Raw Obstacles')

    # 2. Get and Plot the Tight Boundary (The Hexagonal Hull)
    # tight_boundary = find_raw_hexagonal_boundary(gdf_all)
    tight_boundary = find_rotated_rectangular_boundary(gdf_all)

    if tight_boundary and not tight_boundary.is_empty:
        x, y = tight_boundary.exterior.xy
        ax.plot(x, y, color='blue', linestyle='--', linewidth=2, label='Tight Search Boundary')
        ax.fill(x, y, alpha=0.1, fc='blue')

    # 3. Plot Mission Endpoints and Euclidean Path
    # Plotting the dotted line first so it sits behind the markers
    ax.plot([start_p[0], target_p[0]], [start_p[1], target_p[1]],
            color='black', linestyle=':', linewidth=2, alpha=0.8, label='Euclidean Path')

    # Plot Start (Lime Plus) and Target (Red X)
    ax.scatter(*start_p, color='lime', marker='P', s=250, label='START', edgecolor='black', zorder=10)
    ax.scatter(*target_p, color='red', marker='X', s=250, label='TARGET', edgecolor='black', zorder=10)

    # 4. Metrics and Scale Bar
    bounds = gdf_all.total_bounds  # [minx, miny, maxx, maxy]
    width = bounds[2] - bounds[0]
    height = bounds[3] - bounds[1]

    # Draw a scale bar at the bottom left
    ax.plot([bounds[0], bounds[0] + max_length], [bounds[1] - 10, bounds[1] - 10],
            color='black', lw=3)
    ax.text(bounds[0] + max_length / 2, bounds[1] - 12, f"{max_length}m",
            ha='center', va='top', fontweight='bold')

    # 5. Formatting
    ax.set_title(f"Mission Theater: Raw Obstacles & Search Boundary\n"
                 f"Span: {width:.1f}m(W) x {height:.1f}m(H)", fontsize=14)
    ax.set_xlabel("Easting (m)")
    ax.set_ylabel("Northing (m)")
    ax.set_aspect('equal')
    ax.legend(loc='upper right', frameon=True, shadow=True)
    ax.grid(True, linestyle=':', alpha=0.5)

    # Ensure output directory exists and save
    os.makedirs(output_dir, exist_ok=True)
    save_path = os.path.join(output_dir, "raw_tight_boundary_mission.png")
    plt.savefig(save_path, dpi=300, bbox_inches='tight')

    print(f"✔ Mission theater plot saved to: {save_path}")
    plt.show()


# --------------------------------------------------
# Main function to handle the entire workflow
# --------------------------------------------------
def main():
    # 1. Define Paths
    waypoints_with_connectivity_path = "output/waypoints_with_connectivity.gpkg"
    # only_polygon_geometry_obstacles_file_path = "output/all_obstacles_polygon_geometry_only.gpkg"
    rotated_mission_space_file_path = "output/mission_space_rotated_rot_12_deg.gpkg"
    output_dir = "output"
    # Path to the GeoPackage file containing the obstacles
    # gpkg_path = "output/all_obstacles.gpkg"  # Change this path if necessary
    # 1. Define mission endpoints
    # Note: These should be the rotated coordinates if loading the rotated GPKG
    start_rot = (13369600.0, 4300600.0)
    target_rot = (13372400.0, 4301200.0)

    # 2. Path to the rotated obstacles
    gpkg_path = "output/mission_space_rotated_rot_12_deg.gpkg"

    # Check if the GeoPackage file exists
    if not os.path.exists(gpkg_path):
        print(f"⚠️  GeoPackage file {gpkg_path} not found!")
        return

    # Load the GeoPackage file
    gdf_all = gpd.read_file(gpkg_path)

    gdf_all = remove_fully_contained_obstacles(gdf_all)

    gdf_all = clean_and_merge_obstacles(gdf_all)

    # Extract the geometries of the obstacles
    obstacles = []
    for _, row in gdf_all.iterrows():
        obstacles.append({'geometry': row['geometry']})

    # Ensure that the data contains the expected geometry column
    if "geometry" not in gdf_all.columns:
        print("⚠️  No geometry column found in the GeoPackage file!")
        return

    # Print the number of obstacles loaded
    print(f"✔ Loaded {len(gdf_all)} obstacles from {gpkg_path}")

    # waypoint = generate_corner_waypoints(gdf_all)
    generate_detailed_waypoints(gdf_all)

    # Assuming these are your rotated points or original points
    # depending on which GPKG you loaded
    start = (13369600.00, 4300600.00)
    target = (13372463.56, 4300600.00)

    # Call the updated function
    visualize_raw_with_tight_boundary(gdf_all, start, target)

    # 3. Optimized Generation
    # We set a hard ceiling for D_max, but the function will determine D_actual
    # based on the min_wps_per_dim (density-aware allocation).
    MAX_CEILING = 40
    MIN_DENSITY = 15

    df_opt, df_meta, D_actual = generate_zone_based_constraints(
        gpkg_waypoint_path=waypoints_with_connectivity_path,
        gpkg_obstacles_path=rotated_mission_space_file_path,
        D_max=MAX_CEILING,
        min_wps_per_dim=MIN_DENSITY,
        output_dir=output_dir
    )


    # 4. Statistical Reporting
    # Calculating how many of our actual dimensions are 'Transits' vs 'Maneuvers'
    # num_transits = df_meta['is_transit'].sum()
    # num_maneuvers = D_actual - num_transits

    print("\n" + "="*40)
    print("      DYNAMIC WORKFLOW COMPLETE")
    print("="*40)
    # print(f"✔ Actual Dimensions Created: {D_actual} (Ceiling: {MAX_CEILING})")
    # print(f"✔ Total Waypoint Database:   {len(df_opt)} points")
    # print(f"✔ Transit Gaps (Infill):     {num_transits}")
    # print(f"✔ Maneuver Zones (Corners):   {num_maneuvers}")
    print(f"✔ Target Waypoint Density:   ~{MIN_DENSITY} points/dim")
    print("-" * 40)
    print(f"✔ Metadata saved to:        {output_dir}/dimension_metadata.csv")
    print(f"✔ Constraints saved to:     {output_dir}/fpga_dimensions_constraints.csv")
    print("="*40)

    # Optional: Proceed to visualization/population generation
    # generate_and_visualize_population(..., D_actual=D_actual)

if __name__ == "__main__":
    main()