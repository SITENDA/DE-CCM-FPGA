
##  pop_init_strategy/gpkg_to_squares.py

import os
import random
import numpy as np
import geopandas as gpd
import matplotlib.pyplot as plt
import matplotlib.patches as patches
from shapely.geometry import Polygon, Point, box
from shapely.strtree import STRtree

# --------------------------------------------------
# Proxy settings (modify accordingly)
# --------------------------------------------------
os.environ["HTTP_PROXY"] = "http://127.0.0.1:7890"
os.environ["HTTPS_PROXY"] = "http://127.0.0.1:7890"

# --------------------------------------------------
# Constants
# --------------------------------------------------
PLOTS_DIR = "plots/pop_init"
os.makedirs(PLOTS_DIR, exist_ok=True)

CELL_SIZE = 5.0  # meters
NUM_DIMS = 30  # Number of dimensions (grid size)
MARGIN_RATIO = 0.10  # Extra space around obstacle envelope
MAX_OBSTACLES = 16384
USE_SYNTHETIC_START_TARGET = True  # Optional synthetic start/target points

# --------------------------------------------------
# Load GeoPackage (GPKG) obstacles
# --------------------------------------------------
def load_obstacles_from_gpkg(file_path):
    """
    Load obstacles data from GeoPackage.
    """
    gdf_all = gpd.read_file(file_path)
    gdf_all = gdf_all.to_crs(epsg=3857)  # Convert to UTM CRS for proper units
    return gdf_all

# --------------------------------------------------
# Define the grid based on region bounds
# --------------------------------------------------
# Define the bounding box for the region (adjust based on your region of interest)
xmin, ymin, xmax, ymax = 13371000, 4300600, 13372300, 4301100  # Example bounds

# Calculate the number of cells in x and y directions
grid_width = int(np.floor((xmax - xmin) / CELL_SIZE))
grid_height = int(np.floor((ymax - ymin) / CELL_SIZE))

# Initialize the occupancy matrix (1 for free, 0 for occupied)
occupancy_matrix = np.ones((grid_height, grid_width), dtype=int)

# Function to get grid indices based on coordinates
def get_grid_indices(x, y):
    sq_x = int(np.floor((x - xmin) / CELL_SIZE))
    sq_y = int(np.floor((y - ymin) / CELL_SIZE))
    return sq_x, sq_y

# --------------------------------------------------
# Rasterize obstacles and update occupancy grid
# --------------------------------------------------
def update_occupancy_matrix_for_polygon(polygon, occupancy_matrix):
    """
    Update the occupancy matrix with obstacles from polygons.
    """
    for iy in range(occupancy_matrix.shape[0]):
        for ix in range(occupancy_matrix.shape[1]):
            # Get coordinates of the current grid cell
            cell_x_min = xmin + ix * CELL_SIZE
            cell_y_min = ymin + iy * CELL_SIZE
            cell_x_max = cell_x_min + CELL_SIZE
            cell_y_max = cell_y_min + CELL_SIZE

            # Create a polygon for the current grid cell
            cell_polygon = Polygon([(cell_x_min, cell_y_min),
                                    (cell_x_max, cell_y_min),
                                    (cell_x_max, cell_y_max),
                                    (cell_x_min, cell_y_max)])

            # If the obstacle intersects with the grid cell, mark it as occupied (0)
            if polygon.intersects(cell_polygon):
                occupancy_matrix[iy, ix] = 0

# --------------------------------------------------
# Function to generate random points and check if they are in free space
# --------------------------------------------------
def generate_random_points(num_points, occupancy_matrix, xmin, ymin, xmax, ymax):
    points = []

    while len(points) < num_points:
        # Generate random coordinates within the bounding box
        x_rand = random.uniform(xmin, xmax)
        y_rand = random.uniform(ymin, ymax)

        # Get the grid square indices for this random point
        sq_x, sq_y = get_grid_indices(x_rand, y_rand)

        # Check if the point lies in free space (occupancy_matrix[sq_x][sq_y] == 1 means free space)
        if occupancy_matrix[sq_y, sq_x] == 1:
            points.append((x_rand, y_rand))  # Add the point to the list

    return points

# --------------------------------------------------
# Function to visualize the occupancy grid with points
# --------------------------------------------------
def visualize_with_points(occupancy_matrix, bounds, points, num_dims=30, margin_ratio=0.10):
    """
    Visualizes the occupancy grid with points on top.
    """
    xmin, ymin, xmax, ymax = bounds
    width = xmax - xmin
    height = ymax - ymin
    dx = width / num_dims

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

    ax.imshow(occupancy_matrix, cmap="gray_r", origin="lower", extent=(xmin, xmax, ymin, ymax))

    # Plot random points
    for point in points:
        ax.scatter(point[0], point[1], color="blue", s=10, alpha=0.7)

    ax.set_aspect("equal", adjustable="box")
    ax.set_xlim(xmin - 0.02 * width, xmax + 0.02 * width)
    ax.set_ylim(ymin - 0.02 * height, ymax + 0.02 * height)

    ax.set_xlabel("X (meters)")
    ax.set_ylabel("Y (meters)")
    ax.set_title("Occupancy Grid with Initialized Points")

    plt.tight_layout()

    # -------------------------------------------------
    # 7. Save
    # -------------------------------------------------
    out_file = f"{PLOTS_DIR}/gpkg_to_squares.png"
    plt.savefig(out_file, dpi=300, bbox_inches="tight")


    plt.show()

# --------------------------------------------------
# Main function to handle the entire workflow
# --------------------------------------------------
def main():
    # --------------------------------------------------
    # Load obstacles data from GeoPackage
    # --------------------------------------------------
    gpkg_path = "all_keji_obstacles.gpkg"  # Change this to the path to your GeoPackage file
    gdf_all = load_obstacles_from_gpkg(gpkg_path)

    print(f"\nTOTAL OBSTACLES: {len(gdf_all)}")

    # --------------------------------------------------
    # Generate Occupancy Grid
    # --------------------------------------------------
    for idx, row in gdf_all.iterrows():
        geom = row["geometry"]
        if geom.geom_type == "Polygon":
            update_occupancy_matrix_for_polygon(geom, occupancy_matrix)
        elif geom.geom_type == "MultiPolygon":
            for poly in geom:
                update_occupancy_matrix_for_polygon(poly, occupancy_matrix)

    # --------------------------------------------------
    # Generate 100 random points in free space
    # --------------------------------------------------
    random_points = generate_random_points(3000, occupancy_matrix, xmin, ymin, xmax, ymax)

    # Print points and check if they are in an obstacle or free space
    for point in random_points:
        sq_x, sq_y = get_grid_indices(point[0], point[1])
        is_free = occupancy_matrix[sq_y, sq_x] == 1
        print(f"Point: {point}, In Free Space: {is_free}")

    # --------------------------------------------------
    # Visualize the search space with the occupancy grid and initialized points
    # --------------------------------------------------
    visualize_with_points(occupancy_matrix, (xmin, ymin, xmax, ymax), random_points)

if __name__ == "__main__":
    main()
