import numpy as np
import random
import struct
import csv
import os

OUT_DIR = "init_population"
os.makedirs(OUT_DIR, exist_ok=True)

# -------------------------------------------------
# Global configuration
# -------------------------------------------------
NUM_POINTS = 100  # Number of points per dimension
NUM_DIMENSIONS = 30  # Number of DE dimensions (X partitions)
OBSTACLES_DIR = "obstacles/header/"  # Directory where the obstacle header files are stored

# -------------------------------------------------
# Function to Load Obstacles from a Header File
# -------------------------------------------------
def load_obstacles_from_header(filepath):
    """
    Load obstacles from a C header file (dimension_x_obstacles.h).

    Parameters:
    - filepath: Path to the C header file containing the obstacles.

    Returns:
    - np.ndarray: Array of obstacles [x, y, r] in raw order.
    """
    obstacles = []
    with open(filepath, "r") as file:
        lines = file.readlines()
        # Find the start of the UAV_OBSTACLES array
        start_idx = None
        for idx, line in enumerate(lines):
            if "UAV_OBSTACLES" in line:
                start_idx = idx
                break

        # Extract obstacle data from the array
        for line in lines[start_idx + 1:]:
            # Ignore empty lines and comments
            if not line.strip() or "//" in line:
                continue
            # Parse the x, y, r values from the line
            parts = line.strip().strip(',').split(',')
            if len(parts) == 3:
                # Remove the 'f' from each part and convert to float
                x = float(parts[0].strip('f'))
                y = float(parts[1].strip('f'))
                r = float(parts[2].strip('f'))
                obstacles.append([x, y, r])

    return np.array(obstacles)


# -------------------------------------------------
# Obstacle checking
# -------------------------------------------------
def is_point_in_obstacle(x, y, obstacles):
    """
    Check if a point (x, y) is inside any obstacle.

    Parameters:
    - x, y: Coordinates of the point.
    - obstacles: List of obstacles [(x, y, radius)].

    Returns:
    - bool: True if the point is inside any obstacle, False otherwise.
    """
    for ox, oy, r in obstacles:
        distance = np.sqrt((x - ox) ** 2 + (y - oy) ** 2)
        if distance <= r:
            return True  # Point is inside this obstacle
    return False  # Point is not inside any obstacle


# -------------------------------------------------
# Population Generation
# -------------------------------------------------
def generate_population_for_dimension(obstacles, xmin, xmax, ymin, ymax, num_points=NUM_POINTS):
    """
    Generate the initial population for a given dimension.

    Parameters:
    - obstacles: List of obstacles [(x, y, radius)].
    - xmin, xmax: Bounds of the X coordinate for the search space of this dimension.
    - ymin, ymax: Bounds of the Y coordinate (constant for all dimensions).
    - num_points: Number of points to generate (default = 100).

    Returns:
    - List of points [(x, y)] for the given dimension, ensuring no point is inside any obstacle.
    """
    population = []
    while len(population) < num_points:
        # Generate a random point within the bounds of this dimension
        x = random.uniform(xmin, xmax)
        y = random.uniform(ymin, ymax)

        # Check if the point is inside any obstacle
        if not is_point_in_obstacle(x, y, obstacles):
            population.append((x, y))  # Add the point to the population

    return population


# -------------------------------------------------
# Initialize the entire population
# -------------------------------------------------
def initialize_population(xmin, xmax, ymin, ymax, num_dims=NUM_DIMENSIONS):
    """
    Initialize the population for all dimensions.

    Parameters:
    - xmin, xmax: Global bounds for the X coordinate.
    - ymin, ymax: Global bounds for the Y coordinate (constant across all dimensions).
    - num_dims: Number of dimensions (default = 30).

    Returns:
    - List of populations for each dimension, where each population is a list of points [(x, y)].
    """
    all_populations = []

    # Calculate the X bounds for each dimension
    x_partition_width = (xmax - xmin) / num_dims

    for d in range(num_dims):
        # Load the obstacles for the current dimension
        dimension_obstacles = load_obstacles_from_header(f"{OBSTACLES_DIR}dimension_{d}_obstacles.h")

        # Bounds for the current dimension (x-coordinate will vary per dimension)
        dim_xmin = xmin + d * x_partition_width
        dim_xmax = dim_xmin + x_partition_width

        # Generate the population for this dimension
        population = generate_population_for_dimension(dimension_obstacles, dim_xmin, dim_xmax, ymin, ymax, num_points=NUM_POINTS)
        all_populations.append(population)

    return all_populations


# -------------------------------------------------
# Save as binary (MPSoC / DMA friendly)
# -------------------------------------------------
def save_population_binary(population, filepath):
    """
    Save population as raw float32 binary:
    [dim][point][x,y]
    """
    with open(filepath, "wb") as f:
        for dim in population:
            for (x, y) in dim:
                f.write(struct.pack("ff", x, y))

    print(f"✔ Binary population saved to: {filepath}")


# -------------------------------------------------
# Save as CSV (debug / verification)
# -------------------------------------------------
def save_population_csv(population, filepath):
    """
    CSV format:
    dim, point, x, y
    """
    with open(filepath, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["dim", "point", "x", "y"])

        for d, dim in enumerate(population):
            for p, (x, y) in enumerate(dim):
                writer.writerow([d, p, x, y])

    print(f"✔ CSV population saved to: {filepath}")


# -------------------------------------------------
# Save as C header (HLS / simulation)
# -------------------------------------------------
def save_population_header(population, filepath):
    """
    Generates:
    static const float INIT_POP[30][100][2]
    """
    num_dims = len(population)
    num_points = len(population[0]) if num_dims > 0 else 0

    with open(filepath, "w") as f:
        f.write("// ==============================================\n")
        f.write("// Auto-generated UAV initial population\n")
        f.write("// Format: INIT_POP[DIM][POINT][XY]\n")
        f.write("// ==============================================\n\n")

        f.write("#ifndef UAV_INIT_POP_H\n")
        f.write("#define UAV_INIT_POP_H\n\n")

        f.write(f"#define NUM_DIMENSIONS {num_dims}\n")
        f.write(f"#define NUM_POINTS {num_points}\n\n")

        f.write("static const float INIT_POP[NUM_DIMENSIONS][NUM_POINTS][2] = {\n")

        # Loop through each dimension and its corresponding points
        for d, dim in enumerate(population):
            f.write(f"  // Dimension {d}\n  {{\n")
            for (x, y) in dim:
                f.write(f"    {{ {x:.6f}f, {y:.6f}f }}")  # Format points as required
                if (d, dim) != (num_dims - 1, population[-1]) or (x, y) != dim[-1]:
                    f.write(",")  # Avoid trailing commas at the end of each point
                f.write("\n")
            f.write("  },\n")

        f.write("};\n\n")
        f.write("#endif // UAV_INIT_POP_H\n")

    print(f"✔ C header population saved to: {filepath}")


# -------------------------------------------------
# Example Usage
# -------------------------------------------------
def main():
    # -----------------------------------------------------------------------
    # Pre-calculated search space bounds from obstacles for Huangdao district
    # -----------------------------------------------------------------------
    xmin = 13304447.625
    xmax = 13468926.530273
    ymin = 4240651.803223
    ymax = 4457923.146484

    # Initialize the population for all dimensions
    population = initialize_population(xmin, xmax, ymin, ymax, num_dims=NUM_DIMENSIONS)

    # Save the population to files
    save_population_binary(population, f"{OUT_DIR}/init_pop.bin")
    save_population_csv(population, f"{OUT_DIR}/init_pop.csv")
    save_population_header(population, f"{OUT_DIR}/uav_init_pop.h")

    for i, dim_population in enumerate(population):
        print(f"Dimension {i} has {len(dim_population)} points.")


if __name__ == "__main__":
    main()
