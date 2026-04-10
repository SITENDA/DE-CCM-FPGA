import os
import struct
import csv
import numpy as np

from buildings_to_obstacles import save_obstacles_csv

# -------------------------------------------------
# Global configuration
# -------------------------------------------------
NUM_DIMENSIONS = 30  # The number of DE dimensions (X partitions)

# Directories for saving obstacles
OBSTACLES_DIR = "obstacles/"
CSV_DIR = os.path.join(OBSTACLES_DIR, "csv/")
HEADER_DIR = os.path.join(OBSTACLES_DIR, "header/")
OUT_DIR = "init_population"
os.makedirs(CSV_DIR, exist_ok=True)
os.makedirs(HEADER_DIR, exist_ok=True)
os.makedirs(OUT_DIR, exist_ok=True)


def split_obstacles_by_dimension(obstacles, xmin, xmax, ymin, ymax, num_dims=NUM_DIMENSIONS):
    """
    Split the obstacles into 30 groups based on the X-coordinate (divide the X-range into 'num_dims' bins).

    Parameters:
    - obstacles: np.ndarray of shape (N, 3) -> [x, y, r] for each obstacle
    - xmin, xmax: The bounds of the X-axis (from the search space)
    - ymin, ymax: The bounds of the Y-axis (constant across all dimensions)
    - num_dims: The number of dimensions to partition (default = 30)

    Returns:
    - List of 30 arrays, where each array contains the obstacles for the corresponding dimension
    """

    # Calculate the width of each dimension (partition) along the X-axis
    x_partition_width = (xmax - xmin) / num_dims

    # Initialize a list to store obstacles for each dimension
    dimension_obstacles = [[] for _ in range(num_dims)]

    # Loop through all obstacles and assign them to the correct dimension based on X-coordinate
    for x, y, r in obstacles:
        # Determine which dimension the obstacle belongs to based on its X position
        if xmin <= x < xmax:
            dimension_idx = int((x - xmin) // x_partition_width)
            # Ensure the last dimension catches obstacles at xmax
            if dimension_idx == num_dims:  # Handling the right boundary
                dimension_idx -= 1
            dimension_obstacles[dimension_idx].append((x, y, r))

    return dimension_obstacles


def load_obstacles_from_csv(filepath):
    """
    Load obstacles from the CSV file (assumed format: x,y,r).

    Parameters:
    - filepath: Path to the CSV file containing the obstacles.

    Returns:
    - np.ndarray: Array of obstacles [x, y, r] in raw order.
    """
    return np.loadtxt(filepath, delimiter=",", skiprows=1)


def save_obstacles_header(obstacles, filepath):
    """
    Save obstacles as a C header for FPGA integration.
    """
    n = obstacles.shape[0]

    with open(filepath, "w") as f:
        f.write("// ==================================================\n")
        f.write("// Auto-generated UAV obstacle map\n")
        f.write("// Source: OpenStreetMap (OSM)\n")
        f.write("// Format: [x, y, r]\n")
        f.write("// ==================================================\n\n")

        f.write("#ifndef UAV_OBSTACLES_NORMALIZED_H\n")
        f.write("#define UAV_OBSTACLES_NORMALIZED_H\n\n")

        f.write(f"#define UAV_NUM_OBSTACLES {n}\n\n")

        f.write("static const float UAV_OBSTACLES[UAV_NUM_OBSTACLES * 3] = {\n")

        for i, (x, y, r) in enumerate(obstacles):
            f.write(f"    {x:.6f}f, {y:.6f}f, {r:.6f}f")
            if i != n - 1:
                f.write(",")
            f.write("\n")

        f.write("};\n\n")
        f.write("#endif // UAV_OBSTACLES_NORMALIZED_H\n")

    print(f"✔ Obstacles saved to FPGA header: {filepath}")


def main():
    # Define the bounding box of the search space (for Huangdao buildings in your case)
    xmin = 1.3355e7  # example values, adjust according to your dataset
    xmax = 1.3400e7
    ymin = 4.2900e6
    ymax = 4.3500e6

    # Load obstacles from CSV
    obstacles = load_obstacles_from_csv("uav_obstacles_scaled.csv")
    print(f"Loaded {len(obstacles)} obstacles from CSV.")

    # Split obstacles by dimension based on the X bounds
    dimension_obstacles = split_obstacles_by_dimension(obstacles, xmin, xmax, ymin, ymax, num_dims=NUM_DIMENSIONS)

    # Print the number of obstacles per dimension and save them
    for i, dim_obstacles in enumerate(dimension_obstacles):
        print(f"Dimension {i} has {len(dim_obstacles)} obstacles.")

        # Save each dimension's obstacles into a CSV file
        save_obstacles_csv(np.array(dim_obstacles), f"{CSV_DIR}dimension_{i}_obstacles.csv")

        # Save each dimension's obstacles into a header file for FPGA
        save_obstacles_header(np.array(dim_obstacles), f"{HEADER_DIR}dimension_{i}_obstacles.h")