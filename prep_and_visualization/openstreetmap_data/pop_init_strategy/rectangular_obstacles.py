# import os
# import random
# import struct
#
# import geopandas as gpd
# import matplotlib.patches as patches
# import matplotlib.pyplot as plt
# import numpy as np
#
# # --------------------------------------------------
# # Proxy settings (modify accordingly)
# # --------------------------------------------------
# os.environ["HTTP_PROXY"] = "http://127.0.0.1:7890"
# os.environ["HTTPS_PROXY"] = "http://127.0.0.1:7890"
#
# # --------------------------------------------------
# # Constants
# # --------------------------------------------------
# PLOTS_DIR = "plots/pop_init"
# os.makedirs(PLOTS_DIR, exist_ok=True)
#
# CELL_SIZE = 5.0  # meters
# NUM_DIMS = 30  # Number of dimensions (grid size)
# MARGIN_RATIO = 0.10  # Extra space around obstacle envelope
# MAX_OBSTACLES = 16384
# USE_SYNTHETIC_START_TARGET = True  # Optional synthetic start/target points
# POINTS_PER_DIM = 64  # 64 points per dimension
#
#
# # --------------------------------------------------
# # Load GeoPackage (GPKG) obstacles
# # --------------------------------------------------
# def load_obstacles_from_gpkg(file_path):
#     """
#     Load obstacles data from GeoPackage.
#     """
#     gdf_all = gpd.read_file(file_path)
#     gdf_all = gdf_all.to_crs(epsg=3857)  # Convert to UTM CRS for proper units
#     return gdf_all
#
#
# # --------------------------------------------------
# # Define the grid based on region bounds
# # --------------------------------------------------
# # Define the bounding box for the region (adjust based on your region of interest)
# xmin, ymin, xmax, ymax = 13371000, 4300600, 13372300, 4301100  # Example bounds
#
# # Calculate the number of cells in x and y directions
# grid_width = int(np.floor((xmax - xmin) / CELL_SIZE))
# grid_height = int(np.floor((ymax - ymin) / CELL_SIZE))
#
# # Initialize the occupancy matrix (1 for free, 0 for occupied)
# occupancy_matrix = np.ones((grid_height, grid_width), dtype=int)
#
#
# # Function to get grid indices based on coordinates
# def get_grid_indices(x, y):
#     sq_x = int(np.floor((x - xmin) / CELL_SIZE))
#     sq_y = int(np.floor((y - ymin) / CELL_SIZE))
#     return sq_x, sq_y
#
#
# # --------------------------------------------------
# # Convert Polygon to Bounding Rectangles
# # --------------------------------------------------
# def polygon_to_bounding_rectangle(polygon):
#     """
#     Convert a polygon to its axis-aligned bounding rectangle.
#     Returns a tuple of (xmin, ymin, xmax, ymax) for the bounding rectangle.
#     """
#     minx, miny, maxx, maxy = polygon.bounds
#     return minx, miny, maxx, maxy
#
#
# # --------------------------------------------------
# # Update occupancy matrix with bounding rectangles
# # --------------------------------------------------
# def update_occupancy_matrix_for_bounding_rectangles(gdf, occupancy_matrix, num_dims):
#     """
#     Update the occupancy matrix with bounding rectangles for all obstacles.
#     Categorizes rectangles into dimensions based on the x-axis divisions.
#     """
#     # Divide the x-axis into 'num_dims' partitions
#     x_step = (xmax - xmin) / num_dims
#
#     # Initialize a list of lists to categorize rectangles by dimensions
#     rectangles_by_dimension = {i: [] for i in range(num_dims)}
#
#     for idx, row in gdf.iterrows():
#         geom = row["geometry"]
#         if geom.geom_type == "Polygon":
#             minx, miny, maxx, maxy = polygon_to_bounding_rectangle(geom)
#             # Determine which dimensions this rectangle spans
#             start_dim = int((minx - xmin) // x_step)
#             end_dim = int((maxx - xmin) // x_step)
#
#             # Clip the dimensions to be within the valid range
#             start_dim = max(0, start_dim)
#             end_dim = min(num_dims - 1, end_dim)
#
#             # Add the rectangle to all dimensions it spans
#             for dim in range(start_dim, end_dim + 1):
#                 rectangles_by_dimension[dim].append((minx, miny, maxx, maxy))
#
#             # Mark cells within the bounding box as occupied in the occupancy matrix
#             x_min_idx, y_min_idx = get_grid_indices(minx, miny)
#             x_max_idx, y_max_idx = get_grid_indices(maxx, maxy)
#             # Clip the indices to ensure they are within bounds
#             x_min_idx = max(0, min(x_min_idx, grid_width - 1))
#             y_min_idx = max(0, min(y_min_idx, grid_height - 1))
#             x_max_idx = max(0, min(x_max_idx, grid_width - 1))
#             y_max_idx = max(0, min(y_max_idx, grid_height - 1))
#
#             # Mark all cells within the bounding box as occupied (0)
#             for iy in range(y_min_idx, y_max_idx + 1):
#                 for ix in range(x_min_idx, x_max_idx + 1):
#                     occupancy_matrix[iy, ix] = 0
#         elif geom.geom_type == "MultiPolygon":
#             for poly in geom:
#                 minx, miny, maxx, maxy = polygon_to_bounding_rectangle(poly)
#                 # Determine which dimensions this rectangle spans
#                 start_dim = int((minx - xmin) // x_step)
#                 end_dim = int((maxx - xmin) // x_step)
#
#                 # Clip the dimensions to be within the valid range
#                 start_dim = max(0, start_dim)
#                 end_dim = min(num_dims - 1, end_dim)
#
#                 # Add the rectangle to all dimensions it spans
#                 for dim in range(start_dim, end_dim + 1):
#                     rectangles_by_dimension[dim].append((minx, miny, maxx, maxy))
#
#                 # Mark cells within the bounding box as occupied
#                 x_min_idx, y_min_idx = get_grid_indices(minx, miny)
#                 x_max_idx, y_max_idx = get_grid_indices(maxx, maxy)
#                 # Clip the indices to ensure they are within bounds
#                 x_min_idx = max(0, min(x_min_idx, grid_width - 1))
#                 y_min_idx = max(0, min(y_min_idx, grid_height - 1))
#                 x_max_idx = max(0, min(x_max_idx, grid_width - 1))
#                 y_max_idx = max(0, min(y_max_idx, grid_height - 1))
#
#                 # Mark all cells within the bounding box as occupied (0)
#                 for iy in range(y_min_idx, y_max_idx + 1):
#                     for ix in range(x_min_idx, x_max_idx + 1):
#                         occupancy_matrix[iy, ix] = 0
#
#     return rectangles_by_dimension
#
#
# # --------------------------------------------------
# # Generate random points and check if they are in free space within each dimension
# # --------------------------------------------------
# def generate_random_points_per_dimension(occupancy_matrix, num_dims, xmin, ymin, xmax, ymax):
#     all_points = {}
#
#     # Divide the x-axis of the search space into 'num_dims' divisions
#     x_step = (xmax - xmin) / num_dims
#
#     # Generate 64 random points per dimension
#     for dim in range(num_dims):
#         points = []
#         while len(points) < POINTS_PER_DIM:
#             # Generate random coordinates within the bounding box for the current dimension
#             x_rand = random.uniform(xmin + dim * x_step, xmin + (dim + 1) * x_step)
#             y_rand = random.uniform(ymin, ymax)
#
#             # Get the grid square indices for this random point
#             sq_x, sq_y = get_grid_indices(x_rand, y_rand)
#
#             # Check if the point lies in free space (occupancy_matrix[sq_x][sq_y] == 1 means free space)
#             if occupancy_matrix[sq_y, sq_x] == 1:
#                 points.append((x_rand, y_rand))  # Add the point to the list
#
#         all_points[dim] = points
#
#     return all_points
#
#
# # --------------------------------------------------
# # Function to visualize the occupancy grid with points and rectangles per dimension
# # --------------------------------------------------
# def visualize_with_rectangles_and_points_per_dimension(occupancy_matrix, bounds, all_points, rectangles_by_dimension,
#                                                        num_dims=30):
#     """
#     Visualizes the occupancy grid with rectangles and points for each dimension, with dotted lines for divisions.
#     """
#     xmin, ymin, xmax, ymax = bounds
#     width = xmax - xmin
#     height = ymax - ymin
#     dx = width / num_dims
#
#     fig, ax = plt.subplots(figsize=(14, 8))
#
#     # Search space rectangle
#     rect = patches.Rectangle(
#         (xmin, ymin),
#         width,
#         height,
#         linewidth=2.0,
#         edgecolor="black",
#         facecolor="none",
#         label="Search Space"
#     )
#     ax.add_patch(rect)
#
#     ax.imshow(occupancy_matrix, cmap="gray_r", origin="lower", extent=(xmin, xmax, ymin, ymax))
#
#     # Plot bounding rectangles and points per dimension
#     for dim in range(num_dims):
#         # Plot bounding rectangles for the current dimension
#         for rect in rectangles_by_dimension[dim]:
#             ax.add_patch(patches.Rectangle((rect[0], rect[1]), rect[2] - rect[0], rect[3] - rect[1],
#                                            linewidth=2, edgecolor="red", facecolor="none"))
#
#         # Plot random points for the current dimension
#         for point in all_points[dim]:
#             ax.scatter(point[0], point[1], color="blue", s=10, alpha=0.7)
#
#         # Plot the dotted line for the current dimension boundary
#         x_division = xmin + (dim + 1) * (xmax - xmin) / num_dims
#         ax.axvline(x=x_division, color="black", linestyle=":", linewidth=1)
#
#     ax.set_aspect("equal", adjustable="box")
#     ax.set_xlim(xmin - 0.02 * width, xmax + 0.02 * width)
#     ax.set_ylim(ymin - 0.02 * height, ymax + 0.02 * height)
#
#     ax.set_xlabel("X (meters)")
#     ax.set_ylabel("Y (meters)")
#     ax.set_title("Occupancy Grid with Rectangular Obstacles and Initialized Points per Dimension")
#
#     plt.tight_layout()
#
#     # -------------------------------------------------
#     # Save the visualization
#     # -------------------------------------------------
#     out_file = f"{PLOTS_DIR}/gpkg_to_rectangles_per_dimension.png"
#     plt.savefig(out_file, dpi=300, bbox_inches="tight")
#
#     plt.show()
#
# # --------------------------------------------------
# # Function to save rectangular obstacles to a binary file
# # --------------------------------------------------
# def save_rectangles_to_bin(rectangles, filename):
#     """
#     Save the list of rectangles (each represented by two diagonal points)
#     to a binary file, so they can be read by the PS side.
#
#     Each rectangle is stored as 4 x 32-bit floats:
#     (x_min, y_min, x_max, y_max)
#     """
#     with open(filename, 'wb') as bin_file:
#         for rect in rectangles:
#             bin_file.write(struct.pack('4f', *rect))
#
#     num_rects = len(rectangles)
#     bytes_written = num_rects * 4 * 4  # 4 floats × 4 bytes
#
#     print(f"✔ RECTS.BIN written")
#     print(f"  → Rectangles saved : {num_rects}")
#     print(f"  → Expected size   : {bytes_written} bytes")
#
#     return num_rects
#
# # --------------------------------------------------
# # Main function to handle the entire workflow
# # --------------------------------------------------
# def main():
#     # --------------------------------------------------
#     # Load obstacles data from GeoPackage
#     # --------------------------------------------------
#     gpkg_path = "all_keji_obstacles.gpkg"  # Change this to the path to your GeoPackage file
#     gdf_all = load_obstacles_from_gpkg(gpkg_path)
#
#     print(f"\nTOTAL OBSTACLES: {len(gdf_all)}")
#
#     # --------------------------------------------------
#     # Generate Occupancy Grid with Rectangular Obstacles per Dimension
#     # --------------------------------------------------
#     rectangles_by_dimension = update_occupancy_matrix_for_bounding_rectangles(gdf_all, occupancy_matrix, NUM_DIMS)
#
#     # --------------------------------------------------
#     # Generate random points per dimension
#     # --------------------------------------------------
#     all_points = generate_random_points_per_dimension(occupancy_matrix, NUM_DIMS, xmin, ymin, xmax, ymax)
#
#     # --------------------------------------------------
#     # Visualize the grid with rectangular obstacles and points per dimension
#     # --------------------------------------------------
#     visualize_with_rectangles_and_points_per_dimension(occupancy_matrix, (xmin, ymin, xmax, ymax), all_points,
#                                                        rectangles_by_dimension)
#
#     # --------------------------------------------------
#     # Flatten the list of rectangles from all dimensions
#     # --------------------------------------------------
#     all_rectangles = [rect for rect_list in rectangles_by_dimension.values() for rect in rect_list]
#
#     # --------------------------------------------------
#     # Save Rectangles to Binary File (RECTS.BIN)
#     # --------------------------------------------------
#     bin_file_path = "RECTS.BIN"  # Specify the path for the binary file
#     save_rectangles_to_bin(all_rectangles, bin_file_path)
#
#
#
# if __name__ == "__main__":
#     main()


import os
import random
import struct

import geopandas as gpd
import matplotlib.patches as patches
import matplotlib.pyplot as plt
import numpy as np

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
POINTS_PER_DIM = 64  # 64 points per dimension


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
# Convert Polygon to Bounding Rectangles
# --------------------------------------------------
def polygon_to_bounding_rectangle(polygon):
    """
    Convert a polygon to its axis-aligned bounding rectangle.
    Returns a tuple of (xmin, ymin, xmax, ymax) for the bounding rectangle.
    """
    minx, miny, maxx, maxy = polygon.bounds
    return minx, miny, maxx, maxy


# --------------------------------------------------
# Update occupancy matrix with bounding rectangles (per obstacle)
# --------------------------------------------------
def update_occupancy_matrix_for_bounding_rectangles(gdf, occupancy_matrix):
    """
    Update the occupancy matrix with bounding rectangles for all obstacles.
    This will now generate one rectangle per obstacle, without categorizing by dimensions.
    """
    rectangles = []

    for idx, row in gdf.iterrows():
        geom = row["geometry"]
        if geom.geom_type == "Polygon":
            minx, miny, maxx, maxy = polygon_to_bounding_rectangle(geom)
            rectangles.append((minx, miny, maxx, maxy))

            # Mark cells within the bounding box as occupied in the occupancy matrix
            x_min_idx, y_min_idx = get_grid_indices(minx, miny)
            x_max_idx, y_max_idx = get_grid_indices(maxx, maxy)
            # Clip the indices to ensure they are within bounds
            x_min_idx = max(0, min(x_min_idx, grid_width - 1))
            y_min_idx = max(0, min(y_min_idx, grid_height - 1))
            x_max_idx = max(0, min(x_max_idx, grid_width - 1))
            y_max_idx = max(0, min(y_max_idx, grid_height - 1))

            # Mark all cells within the bounding box as occupied (0)
            for iy in range(y_min_idx, y_max_idx + 1):
                for ix in range(x_min_idx, x_max_idx + 1):
                    occupancy_matrix[iy, ix] = 0
        elif geom.geom_type == "MultiPolygon":
            for poly in geom:
                minx, miny, maxx, maxy = polygon_to_bounding_rectangle(poly)
                rectangles.append((minx, miny, maxx, maxy))

                # Mark cells within the bounding box as occupied
                x_min_idx, y_min_idx = get_grid_indices(minx, miny)
                x_max_idx, y_max_idx = get_grid_indices(maxx, maxy)
                # Clip the indices to ensure they are within bounds
                x_min_idx = max(0, min(x_min_idx, grid_width - 1))
                y_min_idx = max(0, min(y_min_idx, grid_height - 1))
                x_max_idx = max(0, min(x_max_idx, grid_width - 1))
                y_max_idx = max(0, min(y_max_idx, grid_height - 1))

                # Mark all cells within the bounding box as occupied (0)
                for iy in range(y_min_idx, y_max_idx + 1):
                    for ix in range(x_min_idx, x_max_idx + 1):
                        occupancy_matrix[iy, ix] = 0

    return rectangles


# --------------------------------------------------
# Generate random points and check if they are in free space
# --------------------------------------------------
def generate_random_points(occupancy_matrix, xmin, ymin, xmax, ymax):
    points = []

    while len(points) < POINTS_PER_DIM:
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
# Function to visualize the occupancy grid with points and rectangles
# --------------------------------------------------
def visualize_with_rectangles_and_points(occupancy_matrix, bounds, all_points, rectangles, num_dims=30):
    """
    Visualizes the occupancy grid with rectangles and points for each dimension, with dotted lines for divisions.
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

    # Plot bounding rectangles and points
    for rect in rectangles:
        ax.add_patch(patches.Rectangle((rect[0], rect[1]), rect[2] - rect[0], rect[3] - rect[1],
                                       linewidth=2, edgecolor="red", facecolor="none"))

    # Plot random points
    for point in all_points:
        ax.scatter(point[0], point[1], color="blue", s=10, alpha=0.7)

    ax.set_aspect("equal", adjustable="box")
    ax.set_xlim(xmin - 0.02 * width, xmax + 0.02 * width)
    ax.set_ylim(ymin - 0.02 * height, ymax + 0.02 * height)

    ax.set_xlabel("X (meters)")
    ax.set_ylabel("Y (meters)")
    ax.set_title("Occupancy Grid with Rectangular Obstacles and Initialized Points")

    plt.tight_layout()

    # -------------------------------------------------
    # Save the visualization
    # -------------------------------------------------
    out_file = f"{PLOTS_DIR}/gpkg_to_rectangles.png"
    plt.savefig(out_file, dpi=300, bbox_inches="tight")

    plt.show()


# --------------------------------------------------
# Function to save rectangular obstacles to a binary file
# --------------------------------------------------
def save_rectangles_to_bin(rectangles, filename):
    """
    Save the list of rectangles (each represented by two diagonal points)
    to a binary file, so they can be read by the PS side.

    Each rectangle is stored as 4 x 32-bit floats:
    (x_min, y_min, x_max, y_max)
    """
    with open(filename, 'wb') as bin_file:
        for rect in rectangles:
            bin_file.write(struct.pack('4f', *rect))

    num_rects = len(rectangles)
    bytes_written = num_rects * 4 * 4  # 4 floats × 4 bytes

    print(f"✔ RECTS.BIN written")
    print(f"  → Rectangles saved : {num_rects}")
    print(f"  → Expected size   : {bytes_written} bytes")

    return num_rects

def print_first_32_rectangles_from_bin(bin_file_path):
    """
    This function will open the RECTS.BIN file, read the first 32 rectangles,
    and print them in the same format used for verification on the PS side.
    Each rectangle is stored as 4 floats: (x_min, y_min, x_max, y_max).
    """
    try:
        with open(bin_file_path, 'rb') as file:
            print("\n🔍 First 32 rectangles from RECTS.BIN:")
            for i in range(32):
                # Each rectangle consists of 4 floats (4 * 4 bytes)
                rect_data = file.read(4 * 4)  # Read 4 floats
                if len(rect_data) < 4 * 4:
                    print(f"❌ Not enough data for rectangle {i}")
                    break
                # Unpack the data into the corresponding floats
                x_min, y_min, x_max, y_max = struct.unpack('4f', rect_data)
                print(f"[{i:04d}] x_min: {x_min:.6f}, y_min: {y_min:.6f}, x_max: {x_max:.6f}, y_max: {y_max:.6f}")
    except Exception as e:
        print(f"❌ Error reading the file: {e}")


# --------------------------------------------------
# Main function to handle the entire workflow
# --------------------------------------------------
def main():
    # # --------------------------------------------------
    # # Load obstacles data from GeoPackage
    # # --------------------------------------------------
    # gpkg_path = "all_keji_obstacles.gpkg"  # Change this to the path to your GeoPackage file
    # gdf_all = load_obstacles_from_gpkg(gpkg_path)
    #
    # print(f"\nTOTAL OBSTACLES: {len(gdf_all)}")
    #
    # # --------------------------------------------------
    # # Generate Occupancy Grid with Rectangular Obstacles
    # # --------------------------------------------------
    # rectangles = update_occupancy_matrix_for_bounding_rectangles(gdf_all, occupancy_matrix)
    #
    # # --------------------------------------------------
    # # Generate random points for free space
    # # --------------------------------------------------
    # all_points = generate_random_points(occupancy_matrix, xmin, ymin, xmax, ymax)
    #
    # # --------------------------------------------------
    # # Visualize the grid with rectangular obstacles and points
    # # --------------------------------------------------
    # visualize_with_rectangles_and_points(occupancy_matrix, (xmin, ymin, xmax, ymax), all_points, rectangles)
    #
    # # --------------------------------------------------
    # # Save Rectangles to Binary File (RECTS.BIN)
    # # --------------------------------------------------
    bin_file_path = "RECTS.BIN"  # Specify the path for the binary file
    # save_rectangles_to_bin(rectangles, bin_file_path)
    #
    # # --------------------------------------------------
    # # Print first 32 rectangles from the RECTS.BIN file
    # # --------------------------------------------------
    print_first_32_rectangles_from_bin(bin_file_path)


if __name__ == "__main__":
    main()
