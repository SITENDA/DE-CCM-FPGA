import os
import numpy as np
import matplotlib.pyplot as plt
import matplotlib.patches as patches
import random
import csv

from extract_osm_obstacles import build_occupancy_grid, generate_population_for_dimension

# -------------------------------------------------
# Output directory
# -------------------------------------------------
OUT_DIR = "plots/pop_init"
os.makedirs(OUT_DIR, exist_ok=True)

# -------------------------------------------------
# Config
# -------------------------------------------------
OBSTACLE_CSV = "uav_obstacles_scaled.csv"  # x,y,r
# POPULATION_CSV = "init_population/init_pop.csv"  # Population CSV with points (dim, point, x, y)
NUM_DIMS = 30
MARGIN_RATIO = 0.10        # extra space around obstacle envelope
MAX_OBSTACLES = 16384
DRAW_EVERY_N = 1           # set to >1 if plotting is slow (e.g., 2, 4, 8)

# -------------------------------------------------
# Optional synthetic start / target
# (purely for visualization sanity)
# -------------------------------------------------
USE_SYNTHETIC_START_TARGET = True

# -------------------------------------------------
# Pre-calculated search space bounds from obstacles
# -------------------------------------------------
xmin = 13304447.625
xmax = 13468926.530273
ymin = 4240651.803223
ymax = 4457923.146484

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
    # 1. Search-space bounds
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
    # Plot setup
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
    # 2. Plot Occupancy Grid (Binary Map)
    # -------------------------------------------------
    ax.imshow(occupancy_grid, cmap="gray_r", origin="lower", extent=(xmin, xmax, ymin, ymax))

    # -------------------------------------------------
    # 3. Optional: Synthetic start / target
    # -------------------------------------------------
    if USE_SYNTHETIC_START_TARGET:
        start = (xmin + 0.05 * width, ymin + 0.5 * height)
        target = (xmax - 0.05 * width, ymax - 0.5 * height)

        ax.scatter(*start, c="green", s=80, marker="o", label="Start")
        ax.text(start[0], start[1], "  Start", color="green", fontsize=9)

        ax.scatter(*target, c="blue", s=80, marker="X", label="Target")
        ax.text(target[0], target[1], "  Target", color="blue", fontsize=9)

    # -------------------------------------------------
    # 4. Formatting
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
    # 5. Save
    # -------------------------------------------------
    out_file = f"{OUT_DIR}/uav_search_space_with_occupancy_grid.png"
    plt.savefig(out_file, dpi=300, bbox_inches="tight")
    plt.show()

    print(f"✔ Saved search space visualization to: {out_file}")


def visualize_search_space_with_obstacles_and_points(num_dims=NUM_DIMS, margin_ratio=MARGIN_RATIO):
    """
    Visualize UAV DE search space with obstacles (plain X–Y space) and initialized points.
    Also initializes points in the entire search space.

    Parameters:
    - num_dims : int
        Number of DE dimensions (x-partitions)
    - margin_ratio : float
        Extra margin around obstacle bounding box
    """

    # Initialize occupancy grid and bounds
    occupancy_grid = np.zeros((577, 306), dtype=np.uint8)  # Example grid (should be your actual occupancy grid)
    bounds = (xmin, ymin, xmax, ymax)  # Example bounds for one dimension
    cell_size = 5.0  # Cell size in meters

    # 1. Generate points for each dimension
    all_points = []
    for d in range(num_dims):
        dimension_bounds = (xmin + d * (xmax - xmin) / num_dims, ymin, xmin + (d + 1) * (xmax - xmin) / num_dims, ymax)
        dimension_points = generate_population_for_dimension(dimension_bounds, occupancy_grid, cell_size)
        all_points.append(dimension_points)

    # Visualize the search space with obstacles and initialized points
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

    # -------------------------------------------------
    # 2. Plot Obstacles (from CSV or your current data)
    # -------------------------------------------------
    obstacles = np.loadtxt(OBSTACLE_CSV, delimiter=",", skiprows=1)
    for i, (x, y, r) in enumerate(obstacles):
        circ = patches.Circle(
            (x, y),
            r,
            facecolor="tab:red",
            edgecolor="none",
            alpha=0.25
        )
        ax.add_patch(circ)

    # -------------------------------------------------
    # 3. Plot Points (the initialized points from each dimension)
    # -------------------------------------------------
    for dimension_points in all_points:
        for x, y in dimension_points:
            ax.scatter(x, y, color="blue", s=10, alpha=0.7)

    # -------------------------------------------------
    # 4. Formatting
    # -------------------------------------------------
    ax.set_aspect("equal", adjustable="box")
    ax.set_xlim(xmin - 0.02 * (xmax - xmin), xmax + 0.02 * (xmax - xmin))
    ax.set_ylim(ymin - 0.02 * (ymax - ymin), ymax + 0.02 * (ymax - ymin))

    ax.set_xlabel("X (meters)")
    ax.set_ylabel("Y (meters)")
    ax.set_title(
        f"UAV DE Search Space with Huangdao Obstacles and Initialized Points\n"
        f"{len(obstacles)} obstacles, {sum(len(points) for points in all_points)} points, {num_dims} dimensions",
        fontsize=12
    )

    ax.grid(True, linestyle=":", alpha=0.5)
    ax.legend(loc="upper right")

    # -------------------------------------------------
    # 5. Save
    # -------------------------------------------------
    out_file = f"{OUT_DIR}/uav_search_space_with_obstacles_and_initialized_points.png"
    plt.savefig(out_file, dpi=300, bbox_inches="tight")
    plt.show()

    print(f"✔ Saved search space visualization to: {out_file}")





def load_population_from_csv(filepath):
    """
    Load population from CSV file.

    Parameters:
    - filepath: Path to the CSV file containing the population data.

    Returns:
    - np.ndarray: Array of population [dim, point, x, y].
    """
    return np.loadtxt(filepath, delimiter=",", skiprows=1)


# -------------------------------------------------
# Entry point
# -------------------------------------------------
if __name__ == "__main__":

    # Visualize search space with obstacles and population points
    # visualize_search_space_with_obstacles(obstacles, population)

    # Load the occupancy grid (using the previously generated build_occupancy_grid function)
    occupancy_grid, bounds = build_occupancy_grid(gdf_all, CELL_SIZE)

    print(f"Occupied cells: {occupancy_grid.sum()}")
    print(f"Total cells: {occupancy_grid.size}")

    xmin, ymin, xmax, ymax = bounds

    # Visualize search space with occupancy grid
    visualize_search_space_with_occupancy_grid(occupancy_grid, bounds)

    # Visualize search space with obstacles and initialized points
    # visualize_search_space_with_obstacles_and_points()

    # Load population from CSV
    print("Loading population...")
    # population = load_population_from_csv(POPULATION_CSV)
    # print(f"Population loaded: {len(population)}")
