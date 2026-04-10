import numpy as np


# Assuming obstacles are loaded from a header file as a list of [x, y, radius]
def load_obstacles_from_header(filepath):
    """
    Load obstacles from a C header file (uav_obstacles_scaled.h).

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
                # Strip the 'f' suffix and convert to float
                x, y, r = map(lambda p: float(p.strip('f')), parts)
                obstacles.append([x, y, r])

    return np.array(obstacles)


def calculate_search_space_bounds(obstacles):
    """
    Calculate the search space bounds (xmin, xmax, ymin, ymax) from the obstacle data.

    Parameters:
    - obstacles: np.ndarray of shape (N, 3) containing obstacle [x, y, r].

    Returns:
    - (xmin, xmax, ymin, ymax): The search space bounds.
    """
    # Get the min and max values for the x and y coordinates, considering the radius for margin
    xmin = np.min(obstacles[:, 0] - obstacles[:, 2])
    xmax = np.max(obstacles[:, 0] + obstacles[:, 2])
    ymin = np.min(obstacles[:, 1] - obstacles[:, 2])
    ymax = np.max(obstacles[:, 1] + obstacles[:, 2])

    return xmin, xmax, ymin, ymax


# Example usage:
def main():
    # Path to your uav_obstacles_scaled.h file
    header_file = "uav_obstacles_scaled.h"

    # Load obstacles from the C header file
    obstacles = load_obstacles_from_header(header_file)
    print(f"Loaded {len(obstacles)} obstacles.")

    # Calculate the bounds of the search space
    xmin, xmax, ymin, ymax = calculate_search_space_bounds(obstacles)
    print(f"Calculated search space bounds:")
    print(f"xmin: {xmin}, xmax: {xmax}, ymin: {ymin}, ymax: {ymax}")


if __name__ == "__main__":
    main()


# Loaded 16384 obstacles.
# Calculated search space bounds:
# xmin: 13304447.625, xmax: 13468926.530273, ymin: 4240651.803223, ymax: 4457923.146484