import matplotlib.pyplot as plt
import matplotlib.patches as patches
import re
import os
import datetime


# Function to parse the obstacle regions data
def parse_obstacle_log(file_path):
    obstacles = []
    # Regular expression to match lines in the log file
    pattern = r"OBSTACLE_REGION_ID: (\d+) , (TOP_LEFT|TOP_RIGHT|BOTTOM_LEFT|BOTTOM_RIGHT): \(([^,]+), ([^)]+)\)"

    # Open the log file and parse it
    with open(file_path, "r") as f:
        lines = f.readlines()

    # Temporary dictionary to store rectangle corners
    region_data = {}

    # Parse each line in the file
    for line in lines:
        match = re.search(pattern, line)
        if match:
            region_id = int(match.group(1))
            corner = match.group(2)
            y = float(match.group(3))
            x = float(match.group(4))

            # Initialize dictionary entry for region if not yet done
            if region_id not in region_data:
                region_data[region_id] = {'top_left': None, 'top_right': None, 'bottom_left': None,
                                          'bottom_right': None}

            # Assign the respective corner point
            region_data[region_id][corner.lower()] = (x, y)

    # Now collect the rectangle data
    for region_id, corners in region_data.items():
        top_left = corners['top_left']
        top_right = corners['top_right']
        bottom_left = corners['bottom_left']
        bottom_right = corners['bottom_right']

        # If all corners are found, store the rectangle
        if None not in [top_left, top_right, bottom_left, bottom_right]:
            obstacles.append({
                'region_id': region_id,
                'x_min': top_left[0],
                'y_min': bottom_left[1],
                'x_max': top_right[0],
                'y_max': top_left[1],
                'points': [top_left, top_right, bottom_left, bottom_right]  # Store the points as well
            })

    return obstacles


# Function to visualize the obstacles and save the figure
def visualize_obstacles(obstacles, output_dir="output"):
    fig, ax = plt.subplots(figsize=(10, 10))

    # Loop through each obstacle and plot the rectangle
    for obstacle in obstacles:
        # Extract points and region ID
        points = obstacle['points']
        region_id = obstacle['region_id']

        # Create rectangle (red for obstacle regions)
        rect = patches.Rectangle(
            (obstacle['x_min'], obstacle['y_min']),
            obstacle['x_max'] - obstacle['x_min'],
            obstacle['y_max'] - obstacle['y_min'],
            linewidth=2, edgecolor='red', facecolor='red', alpha=0.5, label=f"Region {region_id}"
        )
        ax.add_patch(rect)

    # Set the labels and title
    ax.set_xlabel('X Coordinate')
    ax.set_ylabel('Y Coordinate')
    ax.set_title('Obstacle Regions')

    # Set limits to better display the data (ensure that all points are visible)
    min_x = min([ob['x_min'] for ob in obstacles])
    max_x = max([ob['x_max'] for ob in obstacles])
    min_y = min([ob['y_min'] for ob in obstacles])
    max_y = max([ob['y_max'] for ob in obstacles])

    # Apply a margin around the obstacles for better visualization
    margin = 10
    ax.set_xlim([min_x - margin, max_x + margin])
    ax.set_ylim([min_y - margin, max_y + margin])

    # Save the plot with a descriptive name
    timestamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    figure_filename = os.path.join(output_dir, f"obstacle_regions_{timestamp}_{len(obstacles)}_regions.png")
    plt.savefig(figure_filename, dpi=300, bbox_inches='tight')
    print(f"✔ Saved figure to {figure_filename}")

    # Show the plot
    plt.gca().set_aspect('equal', adjustable='box')
    plt.show()


# Main function
def main():
    # Path to your log file
    file_path = "obstacles/obstacle_regions.log"  # Adjust the file path if needed

    # Parse the log file to extract obstacle data
    obstacles = parse_obstacle_log(file_path)

    # Create the output directory if it doesn't exist
    output_dir = "output"  # Adjust this path as needed
    os.makedirs(output_dir, exist_ok=True)

    # Visualize the obstacle regions and save the figure
    visualize_obstacles(obstacles, output_dir)


# Run the main function
if __name__ == "__main__":
    main()
