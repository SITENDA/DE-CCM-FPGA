import os
import osmnx as ox
import geopandas as gpd
import numpy as np
import math
import matplotlib.pyplot as plt
from shapely.geometry import Point  # Import Point from shapely.geometry

# ==========================================================================
# Global Configuration (single source of truth)
# ==========================================================================

# Set up your proxy (modify with your actual proxy values)
os.environ["HTTP_PROXY"] = "http://127.0.0.1:7890"
os.environ["HTTPS_PROXY"] = "http://127.0.0.1:7890"

# Broaden the query to cover a larger region
query = "黄岛区, 青岛市, 山东省, 中国"  # Widening the query to Huangdao District as a whole

# Output directory for storing obstacles
OBSTACLES_DIR = "obstacles/"
CSV_DIR = os.path.join(OBSTACLES_DIR, "csv/")
HEADER_DIR = os.path.join(OBSTACLES_DIR, "header/")
OUT_DIR = "init_population"
os.makedirs(CSV_DIR, exist_ok=True)
os.makedirs(HEADER_DIR, exist_ok=True)
os.makedirs(OUT_DIR, exist_ok=True)

# Hardware limits for obstacle size
MAX_OBSTACLES = 16384  # Number of obstacles to consider
MIN_RADIUS = 2.0  # Minimum obstacle radius in meters
MAX_RADIUS = 50.0  # Maximum obstacle radius in meters
SCALE_FACTOR = 100  # Scale factor for obstacle sizes (adjust for visibility)

# File paths
CSV_OUTPUT_FILE = "uav_obstacles_scaled.csv"
HEADER_OUTPUT_FILE = "uav_obstacles_scaled.h"


# ==========================================================================
# Utility Functions
# ==========================================================================

def normalize(val, vmin, vmax, new_min, new_max):
    """Linear normalization with safety check."""
    if vmax == vmin:
        return new_min
    return new_min + (val - vmin) * (new_max - new_min) / (vmax - vmin)


def scale_obstacles(obstacles, scale_factor):
    """
    Scale the obstacles to a more reasonable size.

    Parameters
    ----------
    obstacles : np.ndarray
        Array of obstacles [x, y, r]
    scale_factor : float
        Scaling factor to apply to obstacle radius

    Returns
    -------
    np.ndarray
        Scaled obstacles [x, y, radius]
    """
    if obstacles.size == 0:
        raise ValueError("No obstacles to scale!")

    scaled_obstacles = obstacles.copy()
    scaled_obstacles[:, 2] *= scale_factor  # Scale the radius (third column)
    return scaled_obstacles


# ==========================================================================
# Core Processing Functions
# ==========================================================================

def load_buildings_from_osm(query):
    """Load building footprints from OpenStreetMap (OSM) for the given query region."""
    # Use osmnx to geocode the query into a geodataframe
    gdf = ox.geocode_to_gdf(query)
    if len(gdf) == 0:
        raise ValueError(f"No buildings found for query: {query}")
    print(f"Buildings loaded: {len(gdf)}")
    return gdf


def buildings_to_circular_obstacles(gdf, max_obs=MAX_OBSTACLES):
    """
    Convert building polygons into circular obstacles (x, y, r).

    Parameters
    ----------
    gdf : GeoDataFrame
        Building footprints in projected CRS (meters)
    max_obs : int
        Maximum number of obstacles (hardware limit)

    Returns
    -------
    np.ndarray of shape (N, 3)
        Circular obstacles [x, y, radius]
    """
    obstacle_list = []

    for geom in gdf.geometry:
        if geom is None or geom.is_empty:
            continue

        c = geom.centroid
        x, y = c.x, c.y

        area = geom.area
        r = math.sqrt(area / math.pi)

        if r < MIN_RADIUS or r > MAX_RADIUS:
            continue

        obstacle_list.append((x, y, r))

    # Sort by radius (largest first)
    obstacle_list.sort(key=lambda o: o[2], reverse=True)

    # Limit to hardware maximum
    obstacle_list = obstacle_list[:max_obs]

    return np.array(obstacle_list, dtype=np.float32)


def save_obstacles_csv(obstacles, filepath):
    """
    Save scaled obstacles to CSV.

    Format:
        x, y, r
    """
    header = "x,y,r"
    np.savetxt(
        filepath,
        obstacles,
        delimiter=",",
        header=header,
        comments="",
        fmt="%.6f"
    )
    print(f"✔ Obstacles saved to CSV: {filepath}")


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


def plot_map_with_obstacles(obstacles, place_name="Qingdao Economic and Technological Development Zone",
                            output_dir=OUT_DIR):
    """
    Plot the map with the obstacles overlaid and save the plot.
    """
    # Fetch the OSM map for the place_name using osmnx
    graph = ox.graph_from_place(place_name, network_type='all')

    # Project the graph to a local UTM CRS (meters)
    graph_projected = ox.project_graph(graph)

    # Plot the graph (map)
    fig, ax = ox.plot_graph(graph_projected, show=False, close=False)

    # Convert obstacles to Lat/Lon coordinates using Shapely Point (corrected method)
    lat_lon_obstacles = []
    for x, y, r in obstacles:
        # Convert projected coordinates (meters) to lat/lon using GeoPandas CRS transformation
        projected_gdf = gpd.GeoDataFrame(geometry=[Point(x, y)], crs='EPSG:3857')  # Use Point from shapely.geometry
        lat_lon = projected_gdf.to_crs(epsg=4326).geometry[0]  # Convert to lat/lon (EPSG:4326)
        lat_lon_obstacles.append((lat_lon.y, lat_lon.x, r))

    # Now plot the obstacles (as red circles) on top of the map
    for lat, lon, r in lat_lon_obstacles:
        circle = plt.Circle((lon, lat), r / 100000, color='r', alpha=0.5)  # Scaling radius for map view
        ax.add_patch(circle)

    # Display the plot
    plt.title(f"Map of {place_name} with Obstacles")

    # Save the plot to the output directory
    plt.savefig(f"{output_dir}/qingdao_with_obstacles.png", dpi=300)

    plt.show()


# ==========================================================================
# Entry Point
# ==========================================================================

def main():
    try:
        # Get building data for Huangdao district (Xin'an Street area)
        gdf = load_buildings_from_osm(query)

        # Convert to obstacles (circular)
        obstacles = buildings_to_circular_obstacles(gdf, MAX_OBSTACLES)
        print(f"Obstacles selected: {len(obstacles)}")
        print("Sample (meters):")
        print(obstacles[:5])

        # Scale obstacles for more reasonable size
        scaled_obstacles = scale_obstacles(obstacles, SCALE_FACTOR)
        print(f"\nScaled obstacles [x, y, r]:")
        print(scaled_obstacles[:5])

        # Save obstacles as CSV and header
        save_obstacles_csv(scaled_obstacles, CSV_OUTPUT_FILE)
        save_obstacles_header(scaled_obstacles, HEADER_OUTPUT_FILE)

        # Visualize on the map
        plot_map_with_obstacles(scaled_obstacles,
                                place_name="青岛市, 山东省, 266500, 中国",
                                output_dir=OUT_DIR)
    except Exception as e:
        print(f"Error: {e}")


if __name__ == "__main__":
    main()
