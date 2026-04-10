##  extract_osm_obstacles.py


import matplotlib.pyplot as plt
import os
import numpy as np
from shapely.geometry import box
from shapely.strtree import STRtree
import matplotlib.patches as patches
import random

from obstacles.obstacles_downloader import fetch_and_save_obstacles, place_to_traverse, features
from pop_init_strategy.gpkg_to_squares import generate_random_points

# ==================================================
# OCCUPANCY GRID PARAMETERS
# ==================================================
CELL_SIZE = 5.0  # meters (fine enough for campus-scale accuracy)

# -------------------------------------------------
# Output directory
# -------------------------------------------------
PLOTS_DIR = "plots/pop_init"
os.makedirs(PLOTS_DIR, exist_ok=True)

# -------------------------------------------------
# Config
# -------------------------------------------------
NUM_DIMS = 30
MARGIN_RATIO = 0.10        # extra space around obstacle envelope
MAX_OBSTACLES = 16384
DRAW_EVERY_N = 1           # set to >1 if plotting is slow (e.g., 2, 4, 8)

# -------------------------------------------------
# Optional synthetic start / target
# (purely for visualization sanity)
# -------------------------------------------------
USE_SYNTHETIC_START_TARGET = True


def visualize_search_space_with_occupancy_grid(occupancy_grid, bounds, num_dims=NUM_DIMS, margin_ratio=MARGIN_RATIO):
    """
    Visualize UAV DE search space using the binary occupancy grid.
    A cell in the grid is either free (0) or occupied (1).

    Parameters
    ----------
    occupancy_grid : np.ndarray
        Binary grid [ny, nx] where 1 represents an obstacle and 0 represents free space
    bounds : tuple
        (xmin, ymin, xmax, ymax) bounds of the search space
    num_dims : int
        Number of DE dimensions (x-partitions)
    margin_ratio : float
        Extra margin around obstacle bounding box
    """

    # Unpack bounds
    xmin, ymin, xmax, ymax = bounds

    width = xmax - xmin
    height = ymax - ymin
    dx = width / num_dims

    # -------------------------------------------------
    # 1. Search-space bounds (with extra margin)
    # -------------------------------------------------
    x_margin = margin_ratio * (xmax - xmin)
    y_margin = margin_ratio * (ymax - ymin)

    xmin = xmin - x_margin
    xmax = xmax + x_margin
    ymin = ymin - y_margin
    ymax = ymax + y_margin

    width = xmax - xmin
    height = ymax - ymin
    dx = width / num_dims

    # -------------------------------------------------
    # 2. Plot setup
    # -------------------------------------------------
    fig, ax = plt.subplots(figsize=(14, 8))

    # Search space rectangle
    rect = patches.Rectangle(
        (xmin, ymin),
        width,
        height,
        linewidth=2.0,
        edgecolor="black",
        facecolor="none",
        label="Search Space"
    )
    ax.add_patch(rect)

    # -------------------------------------------------
    # 3. Plot Occupancy Grid (Binary Map)
    # -------------------------------------------------
    ax.imshow(occupancy_grid, cmap="gray_r", origin="lower", extent=(xmin, xmax, ymin, ymax))

    # -------------------------------------------------
    # 4. DE dimension partitions (bounds for each dimension)
    # -------------------------------------------------
    for d in range(num_dims + 1):
        x_d = xmin + d * dx
        ax.plot(
            [x_d, x_d],
            [ymin, ymax],
            linestyle="--",
            linewidth=0.8,
            color="gray",
            alpha=0.7
        )

        # Label each dimension with its bounds (lower and upper)
        ax.text(
            x_d + dx / 2,
            ymax + 0.02 * height,
            f"Dim {d}: {xmin + d * dx:.1f} - {xmin + (d + 1) * dx:.1f}",
            ha="center",  # Keeps the text centered over the dimension
            va="bottom",  # Starts the text at the bottom and grows upward
            fontsize=8,
            color="black",
            rotation=90  # This flips the direction to vertical
        )

    # -------------------------------------------------
    # 5. Optional: Synthetic start / target
    # -------------------------------------------------
    if USE_SYNTHETIC_START_TARGET:
        start = (xmin + 0.05 * width, ymin + 0.5 * height)
        target = (xmax - 0.05 * width, ymax - 0.5 * height)

        ax.scatter(*start, c="green", s=80, marker="o", label="Start")
        ax.text(start[0], start[1], "  Start", color="green", fontsize=9)

        ax.scatter(*target, c="blue", s=80, marker="X", label="Target")
        ax.text(target[0], target[1], "  Target", color="blue", fontsize=9)

    # -------------------------------------------------
    # 6. Formatting
    # -------------------------------------------------
    ax.set_aspect("equal", adjustable="box")
    ax.set_xlim(xmin - 0.02 * width, xmax + 0.02 * width)
    ax.set_ylim(ymin - 0.02 * height, ymax + 0.02 * height)

    ax.set_xlabel("X (meters)")
    ax.set_ylabel("Y (meters)")
    ax.set_title(
        f"UAV DE Search Space with Occupancy Grid\n"
        f"Occupancy grid resolution: {occupancy_grid.shape[0]} x {occupancy_grid.shape[1]}",
        fontsize=12
    )

    ax.grid(True, linestyle=":", alpha=0.5)
    ax.legend(loc="upper right")

    # -------------------------------------------------
    # 7. Save
    # -------------------------------------------------
    out_file = f"{PLOTS_DIR}/uav_search_space_with_occupancy_grid.png"
    plt.savefig(out_file, dpi=300, bbox_inches="tight")
    plt.show()

    print(f"✔ Saved search space visualization to: {out_file}")


def visualize_search_space_with_occupancy_grid_and_initialized_points(occupancy_grid, bounds, num_dims=30,
                                                                      margin_ratio=0.10):
    """
    Visualize UAV DE search space using the binary occupancy grid and initialized points.
    Two graphs are generated:
    1. One with only the occupancy grid and obstacles.
    2. One with obstacles and the initialized points.

    Parameters:
    - occupancy_grid : np.ndarray
        Binary grid [ny, nx] where 1 represents an obstacle and 0 represents free space
    - bounds : tuple
        (xmin, ymin, xmax, ymax) bounds of the search space
    - num_dims : int
        Number of DE dimensions (x-partitions)
    - margin_ratio : float
        Extra margin around obstacle bounding box
    """
    all_points = []
    xmin, ymin, xmax, ymax = bounds

    # Generate 100 random points per dimension
    for d in range(num_dims):
        # Calculate the bounds for this dimension
        dimension_bounds = (xmin + d * (xmax - xmin) / num_dims, ymin, xmin + (d + 1) * (xmax - xmin) / num_dims, ymax)

        # Generate random points within this dimension using the generate_random_points function
        dimension_points = generate_random_points(100, occupancy_grid, dimension_bounds[0], dimension_bounds[1],
                                                  dimension_bounds[2], dimension_bounds[3])

        # Append the generated points to the list
        all_points.extend(dimension_points)

    # -------------------------------------------------
    # 1. Visualize Occupancy Grid without Points
    # -------------------------------------------------
    visualize_search_space_with_occupancy_grid(occupancy_grid, bounds)

    # -------------------------------------------------
    # 2. Visualize Occupancy Grid with Initialized Points
    # -------------------------------------------------
    xmin, ymin, xmax, ymax = bounds
    fig, ax = plt.subplots(figsize=(14, 8))

    # Search space rectangle
    rect = patches.Rectangle(
        (xmin, ymin),
        xmax - xmin,
        ymax - ymin,
        linewidth=2.0,
        edgecolor="black",
        facecolor="none",
        label="Search Space"
    )
    ax.add_patch(rect)

    ax.imshow(occupancy_grid, cmap="gray_r", origin="lower", extent=(xmin, xmax, ymin, ymax))

    # Plot Initialized Points
    for x, y in all_points:
        ax.scatter(x, y, color="blue", s=10, alpha=0.7)

    ax.set_aspect("equal", adjustable="box")
    ax.set_xlim(xmin - 0.02 * (xmax - xmin), xmax + 0.02 * (xmax - xmin))
    ax.set_ylim(ymin - 0.02 * (ymax - ymin), ymax + 0.02 * (ymax - ymin))

    ax.set_xlabel("X (meters)")
    ax.set_ylabel("Y (meters)")
    ax.set_title(
        f"UAV DE Search Space with Occupancy Grid and Initialized Points\n"
        f"Occupancy grid resolution: {occupancy_grid.shape[0]} x {occupancy_grid.shape[1]}",
        fontsize=12
    )

    ax.grid(True, linestyle=":", alpha=0.5)
    ax.legend(loc="upper right")

    out_file = f"{PLOTS_DIR}/uav_search_space_with_occupancy_grid_and_initialized_points.png"
    plt.savefig(out_file, dpi=300, bbox_inches="tight")
    plt.show()

    print(f"✔ Saved search space visualization to: {out_file}")
def is_point_in_obstacle(x, y, occupancy_grid, bounds, cell_size):
    """
    Check if a point (x, y) is inside an obstacle using the binary occupancy grid.

    Parameters:
    - x, y: Coordinates of the point (in meters).
    - occupancy_grid: The binary occupancy grid (2D numpy array).
    - bounds: The bounds of the search space (xmin, ymin, xmax, ymax).
    - cell_size: The size of each cell in the grid (in meters).

    Returns:
    - bool: True if the point is inside an obstacle, False otherwise.
    """

    # Unpack bounds
    xmin, ymin, xmax, ymax = bounds

    # Ensure the point is within the bounds of the grid
    if x < xmin or x > xmax or y < ymin or y > ymax:
        return False  # Point is out of bounds

    # Convert point coordinates (x, y) into grid cell indices
    grid_x = int((x - xmin) // cell_size)
    grid_y = int((y - ymin) // cell_size)

    # Ensure the indices are within the grid size
    if grid_x < 0 or grid_x >= occupancy_grid.shape[1] or grid_y < 0 or grid_y >= occupancy_grid.shape[0]:
        return False  # Point is outside the grid

    # Check if the corresponding cell in the occupancy grid is occupied (1 means obstacle)
    return occupancy_grid[grid_y, grid_x] == 1


def generate_population_for_dimension(bounds, occupancy_grid, cell_size, num_points=100):
    """
    Generate `num_points` uniformly distributed points in the specified bounds of a dimension,
    ensuring that no point is inside an obstacle.

    Parameters:
    - bounds: Tuple (xmin, ymin, xmax, ymax) defining the search space of the dimension.
    - occupancy_grid: The binary occupancy grid (2D numpy array).
    - cell_size: The size of each grid cell in meters.
    - num_points: Number of points to generate (default is 100).

    Returns:
    - List of points [(x, y)] that are within free space.
    """

    xmin, ymin, xmax, ymax = bounds
    points = []

    # Keep generating points until we have num_points valid points in this dimension
    while len(points) < num_points:
        # Generate a random point within the bounds of the dimension
        x = random.uniform(xmin, xmax)
        y = random.uniform(ymin, ymax)

        # Check if the point is in free space (not inside any obstacle)
        if is_point_in_obstacle(x, y, occupancy_grid, bounds, cell_size) == False:
            points.append((x, y))  # Add the point to the population
        # If point is inside obstacle, just continue to generate a new point

    return points


# ==================================================
# BUILD OCCUPANCY GRID
# ==================================================
def build_occupancy_grid(gdf_obstacles, cell_size):
    """
    Rasterize obstacle geometries into a binary occupancy grid.
    Optimized for Shapely 2.0+ STRtree behavior.
    """
    # 1. Compute bounds
    xmin, ymin, xmax, ymax = gdf_obstacles.total_bounds
    nx = int(np.ceil((xmax - xmin) / cell_size))
    ny = int(np.ceil((ymax - ymin) / cell_size))

    # 2. Prepare spatial index
    # We keep the geometries in a numpy-backed array for fast indexing
    obstacle_geoms = gdf_obstacles.geometry.values
    tree = STRtree(obstacle_geoms)

    # 3. Initialize grid (using boolean or uint8)
    grid = np.zeros((ny, nx), dtype=np.uint8)

    # 4. Rasterize
    for iy in range(ny):
        y_min_cell = ymin + iy * cell_size
        y_max_cell = y_min_cell + cell_size

        for ix in range(nx):
            x_min_cell = xmin + ix * cell_size
            x_max_cell = x_min_cell + cell_size

            cell = box(x_min_cell, y_min_cell, x_max_cell, y_max_cell)

            # tree.query returns indices (integers), not geometries
            indices = tree.query(cell)

            for idx in indices:
                # Use the index to get the actual geometry object
                geom = obstacle_geoms[idx]
                if geom.intersects(cell):
                    grid[iy, ix] = 1
                    break

    return grid, (xmin, ymin, xmax, ymax)


# --------------------------------------------------
# Main function to handle the entire workflow
# --------------------------------------------------
def main():
    # Fetch the obstacles and save them to disk (GeoPackage and CSV)
    gdf_all = fetch_and_save_obstacles(place_to_traverse, features, output_dir="output")

    if gdf_all is None:
        print("⚠️  No obstacles fetched. Exiting.")
        return

    print(f"\nTOTAL OBSTACLES: {len(gdf_all)}")

    # --------------------------------------------------
    # Visualize obstacles on the map
    # --------------------------------------------------
    fig, ax = plt.subplots(figsize=(10, 10))  # Set up figure and axes

    # Plot obstacles
    gdf_all.plot(ax=ax, alpha=0.6)

    # Set the title of the plot
    ax.set_title("SDUST Campus – Dense Obstacle Map with Green Areas")

    # Save the figure (map) to a file (e.g., PNG)
    figure_path = os.path.join(PLOTS_DIR, "SDUST_Obstacle_Map.png")
    plt.savefig(figure_path, dpi=300, bbox_inches="tight")  # Save the figure as PNG

    # Show the plot
    plt.show()

    # Print message indicating the figure has been saved
    print(f"✔ Map figure saved to: {figure_path}")

    # --------------------------------------------------
    # Plot 2: Coordinate Reference Map (With Detailed Grid)
    # --------------------------------------------------
    fig_grid, ax_grid = plt.subplots(figsize=(12, 12))  # Slightly larger for detail

    # Plot obstacles
    gdf_all.plot(ax=ax_grid, alpha=0.7, edgecolor='black', linewidth=0.5)

    # Enable minor ticks to create a fine-grained grid
    ax_grid.minorticks_on()

    # Customize Major Grid (e.g., every 100 units)
    ax_grid.grid(which='major', linestyle='-', linewidth='0.8', color='red', alpha=0.5)

    # Customize Minor Grid (e.g., every 10 or 20 units)
    ax_grid.grid(which='minor', linestyle=':', linewidth='0.5', color='gray', alpha=0.3)

    # Add Coordinate labels to both sides for easier tracking
    ax_grid.tick_params(top=True, labeltop=True, right=True, labelright=True)

    ax_grid.set_title("SDUST Campus – Coordinate Reference Grid (UTM Meters)")
    ax_grid.set_xlabel("Easting (m)")
    ax_grid.set_ylabel("Northing (m)")

    # Save the grid map
    grid_figure_path = os.path.join(PLOTS_DIR, "SDUST_Coordinate_Grid_Map.png")
    plt.savefig(grid_figure_path, dpi=300, bbox_inches="tight")

    plt.show()

    print(f"✔ Grid figure saved to: {grid_figure_path}")
    print("💡 Tip: Use the red major lines and gray dotted minor lines to estimate sub-meter coordinates.")

    # --------------------------------------------------
    # Generate Occupancy Grid
    # --------------------------------------------------
    occupancy_grid, bounds = build_occupancy_grid(gdf_all, CELL_SIZE)

    print(f"Occupied cells: {occupancy_grid.sum()}")
    print(f"Total cells: {occupancy_grid.size}")

    xmin, ymin, xmax, ymax = bounds

    # --------------------------------------------------
    # Visualize the occupancy grid
    # --------------------------------------------------
    plt.figure(figsize=(10, 10))
    plt.imshow(
        occupancy_grid,
        cmap="gray_r",
        origin="lower",
        extent=(xmin, xmax, ymin, ymax)
    )
    plt.title(f"SDUST Occupancy Grid ({CELL_SIZE} m resolution)")
    plt.xlabel("X (meters)")
    plt.ylabel("Y (meters)")
    plt.tight_layout()

    # Save the occupancy grid figure (grid visualization)
    grid_figure_path = os.path.join(PLOTS_DIR, "SDUST_Occupancy_Grid_5m.png")
    plt.savefig(grid_figure_path, dpi=300)

    # Show the plot
    plt.show()

    # Print message indicating the grid figure has been saved
    print(f"✔ Saved SDUST_Occupancy_Grid_5m.png")

    # --------------------------------------------------
    # Generate points for each dimension
    # --------------------------------------------------
    all_points = []
    for d in range(NUM_DIMS):
        dimension_bounds = (xmin + d * (xmax - xmin) / NUM_DIMS, ymin, xmin + (d + 1) * (xmax - xmin) / NUM_DIMS, ymax)
        dimension_points = generate_population_for_dimension(dimension_bounds, occupancy_grid, CELL_SIZE)
        all_points.extend(dimension_points)

    # --------------------------------------------------
    # Visualize the search space with the occupancy grid and initialized points
    # --------------------------------------------------
    visualize_search_space_with_occupancy_grid_and_initialized_points(occupancy_grid, bounds)


# --------------------------------------------------
# Run the main function
# --------------------------------------------------
if __name__ == "__main__":
    main()
