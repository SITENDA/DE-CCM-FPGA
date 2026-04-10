import math
import os

import geopandas as gpd
import matplotlib.patches as patches
import matplotlib.pyplot as plt
from shapely.geometry import Polygon, LineString, Point

from clean_and_merge import remove_fully_contained_obstacles, clean_and_merge_obstacles
from find_boundary_points import find_boundary_points, find_hexagonal_boundary_points

MAX_LENGTH = 10
MINIMUM_DISTANCE_APART = MAX_LENGTH  # in meters (change as per your requirements)

# --------------------------------------------------
# Function to break down polygons into smaller polygons
# --------------------------------------------------
def break_polygon(polygon, max_length=MAX_LENGTH):
    """
    Breaks down a polygon into smaller polygons such that each polygon has a maximum width and height of max_length.
    """
    minx, miny, maxx, maxy = polygon.bounds
    width = maxx - minx
    height = maxy - miny

    # Split the polygon if width or height exceeds max_length
    if width > max_length or height > max_length:
        x_steps = math.ceil(width / max_length)
        y_steps = math.ceil(height / max_length)

        new_polygons = []

        # Create smaller polygons by subdividing the original polygon
        for i in range(x_steps):
            for j in range(y_steps):
                # Define new bounds for the smaller polygon
                new_minx = minx + i * max_length
                new_maxx = minx + (i + 1) * max_length
                new_miny = miny + j * max_length
                new_maxy = miny + (j + 1) * max_length

                # Create the new sub-polygon from the bounds
                new_polygon = Polygon([
                    (new_minx, new_miny),
                    (new_maxx, new_miny),
                    (new_maxx, new_maxy),
                    (new_minx, new_maxy),
                    (new_minx, new_miny)
                ])

                # Check if the new polygon is valid
                if polygon.intersects(new_polygon):
                    new_polygons.append(new_polygon)

        return new_polygons
    else:
        return [polygon]
# --------------------------------------------------
# Function to break down lines into smaller lines
# --------------------------------------------------
def break_linestring(linestring, max_length=MAX_LENGTH):
    """
    Breaks down a linestring into smaller lines that are no longer than max_length.
    """
    coords = list(linestring.coords)
    new_lines = []

    # Create new lines by cutting the original line into pieces
    for i in range(0, len(coords) - 1, 2):
        segment = LineString([coords[i], coords[i + 1]])

        # If the length of the segment exceeds the max_length, break it further
        while segment.length > max_length:
            # Find the midpoint and split the line
            midpoint = segment.interpolate(0.5, normalized=True)
            new_line = LineString([segment.coords[0], midpoint.coords[0]])
            new_lines.append(new_line)

            segment = LineString([midpoint.coords[0], segment.coords[-1]])

        new_lines.append(segment)

    return new_lines


# --------------------------------------------------
# Function to visualize aggregated obstacles and the hexagonal inner boundary with descriptive labels
# --------------------------------------------------
def visualize_aggregated_with_hexagonal_inner_boundary(aggregated_obstacles, output_dir="output", max_length=MAX_LENGTH):
    fig, ax = plt.subplots(figsize=(10, 10))

    # Plot Obstacles
    for geometry in aggregated_obstacles:
        if isinstance(geometry, Polygon):
            minx, miny, maxx, maxy = geometry.bounds
            rect = patches.Rectangle((minx, miny), maxx - minx, maxy - miny,
                                     linewidth=1, edgecolor='red', facecolor='red', alpha=0.5)
            ax.add_patch(rect)

    # Calculate the size of the search space
    min_x = min([ob.bounds[0] for ob in aggregated_obstacles])
    max_x = max([ob.bounds[2] for ob in aggregated_obstacles])
    min_y = min([ob.bounds[1] for ob in aggregated_obstacles])
    max_y = max([ob.bounds[3] for ob in aggregated_obstacles])

    width = max_x - min_x
    height = max_y - min_y

    # Add scale bars for the width and height
    scale_bar_length = max_length  # This will be the scale bar length (use the MAX_LENGTH used for refinement)
    ax.plot([min_x, min_x + scale_bar_length], [min_y, min_y], color='black', lw=3, label=f"{scale_bar_length} meters")
    ax.text(min_x + scale_bar_length / 2, min_y - 2, f"{scale_bar_length} m", ha='center', va='top', fontsize=12)

    # Find the tight boundary (hexagonal boundary)
    tight_boundary = find_hexagonal_boundary_points(aggregated_obstacles)

    # Plot the hexagonal Boundary
    if tight_boundary.geom_type == 'Polygon':
        x, y = tight_boundary.exterior.xy
        ax.plot(x, y, color='blue', linestyle='--', linewidth=2, label='UAV Search Boundary')
        ax.fill(x, y, alpha=0.1, fc='blue')

    # Set the labels and title with the dimensions of the search space
    ax.set_xlabel('X Coordinate')
    ax.set_ylabel('Y Coordinate')
    ax.set_title(f'Aggregated Obstacle Regions with Hexagonal Inner Boundary\n'
                 f'Search Space: {width:.2f} m (Width) x {height:.2f} m (Height)')

    # Apply equal aspect ratio
    plt.gca().set_aspect('equal', adjustable='box')

    # Save and Show the plot
    os.makedirs(output_dir, exist_ok=True)
    plt.savefig(os.path.join(output_dir, f"tight_boundary_visualization_with_metrics_unit_length_{MAX_LENGTH}.png"), dpi=300)
    plt.show()

def refine_obstacles(obstacles, max_length=MAX_LENGTH):
    refined_obstacles = []

    for ob in obstacles:
        geometry = ob['geometry']

        if isinstance(geometry, Polygon):
            # Break down the polygon if necessary
            refined_obstacles.extend(break_polygon(geometry, max_length))
        elif isinstance(geometry, LineString):
            # Break down the line if necessary
            refined_obstacles.extend(break_linestring(geometry, max_length))
        elif isinstance(geometry, Point):
            refined_obstacles.append(geometry)

    return refined_obstacles

# --------------------------------------------------
# Function to save the refined obstacles to GeoPackage and CSV
# --------------------------------------------------
def save_refined_obstacles(refined_obstacles, output_dir="output", filename="refined_obstacles"):
    """
    Saves obstacles to GeoPackage and CSV.
    Ensures CRS is defined and returns the GeoDataFrame for further use.
    """
    os.makedirs(output_dir, exist_ok=True)

    # 1. Convert input to GeoDataFrame if it isn't one already
    if not isinstance(refined_obstacles, gpd.GeoDataFrame):
        gdf = gpd.GeoDataFrame(geometry=refined_obstacles)
    else:
        gdf = refined_obstacles.copy()

    # 2. Set/Ensure CRS (EPSG:3857 uses meters, ideal for UAV pathing)
    if gdf.crs is None:
        gdf.set_crs(epsg=3857, inplace=True)

    # 3. Save to GeoPackage (engine='pyogrio' is faster and more robust)
    gpkg_path = os.path.join(output_dir, f"{filename}.gpkg")
    gdf.to_file(gpkg_path, layer="obstacles", driver="GPKG", engine="pyogrio")
    print(f"✔ Saved GeoPackage: {gpkg_path}")

    # 4. Save to CSV
    # Note: CSVs don't store spatial data well, so we often keep the WKT string
    csv_path = os.path.join(output_dir, f"{filename}.csv")
    gdf.to_csv(csv_path, index=False)
    print(f"✔ Saved CSV: {csv_path}")

    # CRITICAL: Return the object so your main() function can use it!
    return gdf

    return gdf_refined

# --------------------------------------------------
# Function to recursively aggregate adjacent obstacles into larger ones
# --------------------------------------------------
def aggregate_obstacles(refined_obstacles, max_length=MAX_LENGTH):
    """
    Recursively combines adjacent squares into larger rectangles. It checks for adjacent squares
    and merges them into larger rectangles wherever possible, until no more merges are possible.
    """
    aggregated_obstacles = []
    remaining_obstacles = refined_obstacles[:]

    # Helper function to attempt merging with adjacent obstacles
    def try_merge(obstacle):
        x_min, y_min, x_max, y_max = obstacle.bounds

        for idx, next_obstacle in enumerate(remaining_obstacles):
            if next_obstacle == obstacle:
                continue

            next_x_min, next_y_min, next_x_max, next_y_max = next_obstacle.bounds

            merged = False
            # Check if adjacent horizontally (same y-range)
            if y_min == next_y_min and x_max >= next_x_min and x_min <= next_x_max:
                # Merge horizontally
                new_x_min = min(x_min, next_x_min)
                new_x_max = max(x_max, next_x_max)
                new_y_min = y_min
                new_y_max = max(y_max, next_y_max)

                merged_rect = Polygon([
                    (new_x_min, new_y_min),
                    (new_x_max, new_y_min),
                    (new_x_max, new_y_max),
                    (new_x_min, new_y_max),
                    (new_x_min, new_y_min)
                ])

                remaining_obstacles.pop(idx)
                return merged_rect, True

            # Check if adjacent vertically (same x-range)
            elif x_min == next_x_min and y_max >= next_y_min and y_min <= next_y_max:
                # Merge vertically
                new_x_min = x_min
                new_x_max = x_max
                new_y_min = min(y_min, next_y_min)
                new_y_max = max(y_max, next_y_max)

                merged_rect = Polygon([
                    (new_x_min, new_y_min),
                    (new_x_max, new_y_min),
                    (new_x_max, new_y_max),
                    (new_x_min, new_y_max),
                    (new_x_min, new_y_min)
                ])

                remaining_obstacles.pop(idx)
                return merged_rect, True

        return obstacle, False

    # Recursively attempt merging adjacent obstacles until no more merges can be made
    while remaining_obstacles:
        obstacle = remaining_obstacles.pop(0)
        merged_rect, did_merge = try_merge(obstacle)

        if did_merge:
            # If we successfully merged, add the merged rectangle back to the list and continue trying
            remaining_obstacles.insert(0, merged_rect)
        else:
            # If no merge occurred, keep the obstacle as is
            aggregated_obstacles.append(merged_rect)

    return aggregated_obstacles

# --------------------------------------------------
# Function to visualize aggregated obstacles and save the figure with added scale and title
# --------------------------------------------------
def visualize_aggregated_obstacles(aggregated_obstacles, output_dir="output", max_length=MAX_LENGTH):
    fig, ax = plt.subplots(figsize=(10, 10))

    # Loop through each obstacle and plot the rectangle or line
    for geometry in aggregated_obstacles:
        if isinstance(geometry, Polygon):
            # Create rectangle from polygon
            minx, miny, maxx, maxy = geometry.bounds
            rect = patches.Rectangle((minx, miny), maxx - minx, maxy - miny,
                                     linewidth=2, edgecolor='red', facecolor='red', alpha=0.5)
            ax.add_patch(rect)
        elif isinstance(geometry, LineString):
            # Plot the line
            x, y = geometry.xy
            ax.plot(x, y, color='blue', lw=2)
        elif isinstance(geometry, Point):
            # Plot the point
            ax.plot(geometry.x, geometry.y, 'ko', markersize=8)

    # Calculate the size of the search space
    min_x = min([ob.bounds[0] for ob in aggregated_obstacles])
    max_x = max([ob.bounds[2] for ob in aggregated_obstacles])
    min_y = min([ob.bounds[1] for ob in aggregated_obstacles])
    max_y = max([ob.bounds[3] for ob in aggregated_obstacles])

    # Add scale bars for the width and height
    width = max_x - min_x
    height = max_y - min_y

    scale_bar_length = max_length  # This will be the scale bar length (use the MAX_LENGTH used for refinement)
    ax.plot([min_x, min_x + scale_bar_length], [min_y, min_y], color='black', lw=3, label=f"{scale_bar_length} meters")
    ax.text(min_x + scale_bar_length / 2, min_y - 2, f"{scale_bar_length} m", ha='center', va='top', fontsize=12)

    # Set the labels and title with the dimensions of the search space
    ax.set_xlabel('X Coordinate')
    ax.set_ylabel('Y Coordinate')
    ax.set_title(f'Aggregated Obstacle Regions\nSearch Space: {width:.2f} m (Width) x {height:.2f} m (Height)')

    # Apply equal aspect ratio
    plt.gca().set_aspect('equal', adjustable='box')

    # Save the plot with a descriptive name that includes MAX_LENGTH in the title
    figure_filename = os.path.join(output_dir, f"aggregated_obstacles_{len(aggregated_obstacles)}_obstacles_{max_length}m_unit_square.png")
    plt.savefig(figure_filename, dpi=300, bbox_inches='tight')
    print(f"✔ Saved figure to {figure_filename}")

    # Show the plot
    plt.show()


# --------------------------------------------------
# Function to visualize refined obstacles and save the figure with added scale and title
# --------------------------------------------------
def visualize_refined_obstacles(refined_obstacles, output_dir="output", max_length=MAX_LENGTH):
    fig, ax = plt.subplots(figsize=(10, 10))

    # Loop through each obstacle and plot the rectangle or line
    for geometry in refined_obstacles:
        if isinstance(geometry, Polygon):
            # Create rectangle from polygon
            minx, miny, maxx, maxy = geometry.bounds
            rect = patches.Rectangle((minx, miny), maxx - minx, maxy - miny,
                                     linewidth=2, edgecolor='red', facecolor='red', alpha=0.5)
            ax.add_patch(rect)
        elif isinstance(geometry, LineString):
            # Plot the line
            x, y = geometry.xy
            ax.plot(x, y, color='blue', lw=2)
        elif isinstance(geometry, Point):
            # Plot the point
            ax.plot(geometry.x, geometry.y, 'ko', markersize=8)

    # Calculate the size of the search space
    min_x = min([ob.bounds[0] for ob in refined_obstacles])
    max_x = max([ob.bounds[2] for ob in refined_obstacles])
    min_y = min([ob.bounds[1] for ob in refined_obstacles])
    max_y = max([ob.bounds[3] for ob in refined_obstacles])

    # Add scale bars for the width and height
    width = max_x - min_x
    height = max_y - min_y

    scale_bar_length = max_length  # This will be the scale bar length (use the MAX_LENGTH used for refinement)
    ax.plot([min_x, min_x + scale_bar_length], [min_y, min_y], color='black', lw=3, label=f"{scale_bar_length} meters")
    ax.text(min_x + scale_bar_length / 2, min_y - 2, f"{scale_bar_length} m", ha='center', va='top', fontsize=12)

    # Set the labels and title with the dimensions of the search space
    ax.set_xlabel('X Coordinate')
    ax.set_ylabel('Y Coordinate')
    ax.set_title(f'Refined Obstacle Regions\nSearch Space: {width:.2f} m (Width) x {height:.2f} m (Height)')

    # Apply equal aspect ratio
    plt.gca().set_aspect('equal', adjustable='box')

    # Save the plot with a descriptive name that includes MAX_LENGTH in the title
    figure_filename = os.path.join(output_dir, f"refined_obstacles_{len(refined_obstacles)}_obstacles_{max_length}m_unit_square.png")
    plt.savefig(figure_filename, dpi=300, bbox_inches='tight')
    print(f"✔ Saved figure to {figure_filename}")

    # Show the plot
    plt.show()

# --------------------------------------------------
# Function to visualize aggregated obstacles and the inner boundary
# --------------------------------------------------
def visualize_aggregated_with_inner_boundary(aggregated_obstacles, output_dir="output", max_length=MAX_LENGTH):
    fig, ax = plt.subplots(figsize=(10, 10))

    # Loop through each obstacle and plot the rectangle or line
    for geometry in aggregated_obstacles:
        if isinstance(geometry, Polygon):
            # Create rectangle from polygon
            minx, miny, maxx, maxy = geometry.bounds
            rect = patches.Rectangle((minx, miny), maxx - minx, maxy - miny,
                                     linewidth=2, edgecolor='red', facecolor='red', alpha=0.5)
            ax.add_patch(rect)

    # Calculate the size of the search space
    min_x = min([ob.bounds[0] for ob in aggregated_obstacles])
    max_x = max([ob.bounds[2] for ob in aggregated_obstacles])
    min_y = min([ob.bounds[1] for ob in aggregated_obstacles])
    max_y = max([ob.bounds[3] for ob in aggregated_obstacles])

    # Add scale bars for the width and height
    width = max_x - min_x
    height = max_y - min_y

    scale_bar_length = max_length  # This will be the scale bar length (use the MAX_LENGTH used for refinement)
    ax.plot([min_x, min_x + scale_bar_length], [min_y, min_y], color='black', lw=3, label=f"{scale_bar_length} meters")
    ax.text(min_x + scale_bar_length / 2, min_y - 2, f"{scale_bar_length} m", ha='center', va='top', fontsize=12)

    # Find the inner boundary points
    inner_boundary_points = find_boundary_points(aggregated_obstacles)
    top_left = inner_boundary_points["top_left"]
    top_right = inner_boundary_points["top_right"]
    bottom_left = inner_boundary_points["bottom_left"]
    bottom_right = inner_boundary_points["bottom_right"]

    # Plot the inner boundary as a polygon (rectangle)
    inner_boundary = Polygon([top_left, top_right, bottom_right, bottom_left, top_left])
    x, y = inner_boundary.exterior.xy
    ax.fill(x, y, alpha=0.2, fc='yellow', label='Inner Boundary')

    # Set the labels and title with the dimensions of the search space
    ax.set_xlabel('X Coordinate')
    ax.set_ylabel('Y Coordinate')
    ax.set_title(f'Aggregated Obstacle Regions with Inner Boundary\nSearch Space: {width:.2f} m (Width) x {height:.2f} m (Height)')

    # Apply equal aspect ratio
    plt.gca().set_aspect('equal', adjustable='box')

    # Save the plot with a descriptive name that includes MAX_LENGTH in the title
    figure_filename = os.path.join(output_dir, f"aggregated_obstacles_with_inner_boundary_{len(aggregated_obstacles)}_obstacles_{max_length}m_unit_square.png")
    plt.savefig(figure_filename, dpi=300, bbox_inches='tight')
    print(f"✔ Saved figure to {figure_filename}")

    # Show the plot
    plt.show()

# --------------------------------------------------
# Function to visualize refined obstacles and the inner boundary
# --------------------------------------------------
def visualize_refined_with_inner_boundary(refined_obstacles, output_dir="output", max_length=MAX_LENGTH):
    fig, ax = plt.subplots(figsize=(10, 10))

    # Loop through each obstacle and plot the rectangle or line
    for geometry in refined_obstacles:
        if isinstance(geometry, Polygon):
            # Create rectangle from polygon
            minx, miny, maxx, maxy = geometry.bounds
            rect = patches.Rectangle((minx, miny), maxx - minx, maxy - miny,
                                     linewidth=2, edgecolor='red', facecolor='red', alpha=0.5)
            ax.add_patch(rect)

    # Calculate the size of the search space
    min_x = min([ob.bounds[0] for ob in refined_obstacles])
    max_x = max([ob.bounds[2] for ob in refined_obstacles])
    min_y = min([ob.bounds[1] for ob in refined_obstacles])
    max_y = max([ob.bounds[3] for ob in refined_obstacles])

    # Add scale bars for the width and height
    width = max_x - min_x
    height = max_y - min_y

    scale_bar_length = max_length  # This will be the scale bar length (use the MAX_LENGTH used for refinement)
    ax.plot([min_x, min_x + scale_bar_length], [min_y, min_y], color='black', lw=3, label=f"{scale_bar_length} meters")
    ax.text(min_x + scale_bar_length / 2, min_y - 2, f"{scale_bar_length} m", ha='center', va='top', fontsize=12)

    # Find the inner boundary points
    inner_boundary_points = find_boundary_points(refined_obstacles)
    top_left = inner_boundary_points["top_left"]
    top_right = inner_boundary_points["top_right"]
    bottom_left = inner_boundary_points["bottom_left"]
    bottom_right = inner_boundary_points["bottom_right"]

    # Plot the inner boundary as a polygon (rectangle)
    inner_boundary = Polygon([top_left, top_right, bottom_right, bottom_left, top_left])
    x, y = inner_boundary.exterior.xy
    ax.fill(x, y, alpha=0.2, fc='yellow', label='Inner Boundary')

    # Set the labels and title with the dimensions of the search space
    ax.set_xlabel('X Coordinate')
    ax.set_ylabel('Y Coordinate')
    ax.set_title(f'Refined Obstacle Regions with Inner Boundary\nSearch Space: {width:.2f} m (Width) x {height:.2f} m (Height)')

    # Apply equal aspect ratio
    plt.gca().set_aspect('equal', adjustable='box')

    # Save the plot with a descriptive name that includes MAX_LENGTH in the title
    figure_filename = os.path.join(output_dir, f"refined_obstacles_with_inner_boundary_{len(refined_obstacles)}_obstacles_{max_length}m_unit_square.png")
    plt.savefig(figure_filename, dpi=300, bbox_inches='tight')
    print(f"✔ Saved figure to {figure_filename}")

    # Show the plot
    plt.show()


# --------------------------------------------------
# Main function to handle the entire workflow
# --------------------------------------------------
def main():
    # Path to the GeoPackage file containing the obstacles
    # gpkg_path = "output/all_obstacles.gpkg"  # Change this path if necessary
    # 1. Define mission endpoints
    # Note: These should be the rotated coordinates if loading the rotated GPKG
    start = (13369600.0, 4300600.0)
    target = (13372400.0, 4301200.0)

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

    # Ensure that the data contains the expected geometry column
    if "geometry" not in gdf_all.columns:
        print("⚠️  No geometry column found in the GeoPackage file!")
        return

    # Print the number of obstacles loaded
    print(f"✔ Loaded {len(gdf_all)} obstacles from {gpkg_path}")

    # Extract the geometries of the obstacles
    obstacles = []
    for _, row in gdf_all.iterrows():
        obstacles.append({'geometry': row['geometry']})

    # Refine obstacles
    refined_obstacles = refine_obstacles(obstacles)

    # Print the total number of refined obstacles
    print(f"✔ Total refined obstacles: {len(refined_obstacles)}")

    # Aggregate obstacles into larger rectangles
    aggregated_obstacles = aggregate_obstacles(refined_obstacles)

    # Print the total number of aggregated obstacles
    print(f"✔ Total aggregated obstacles: {len(aggregated_obstacles)}")

    # Save the aggregated obstacles
    save_refined_obstacles(aggregated_obstacles)

    # Visualize the aggregated obstacles
    visualize_aggregated_obstacles(aggregated_obstacles)
    visualize_aggregated_with_hexagonal_inner_boundary(aggregated_obstacles)

if __name__ == "__main__":
    main()
