import geopandas as gpd
import os
import math
from shapely.geometry import Polygon, LineString, Point

MAX_LENGTH = 100  # Maximum length for line string segments

# --------------------------------------------------
# Function to create a square from a point
# --------------------------------------------------
def point_to_square(point, size=2):
    """
    Converts a point into a square polygon of the given size centered at the point.
    The square has sides of length 'size'.
    """
    x, y = point.x, point.y
    half_size = size / 2

    # Create square around the point
    return Polygon([
        (x - half_size, y - half_size),
        (x - half_size, y + half_size),
        (x + half_size, y + half_size),
        (x + half_size, y - half_size),
        (x - half_size, y - half_size)
    ])


# --------------------------------------------------
# Function to create a square from a line segment
# --------------------------------------------------
def line_to_square(line, max_length=MAX_LENGTH):
    """
    Converts a line segment into small squares of max_length size.
    """
    coords = list(line.coords)
    new_geometries = []

    # Create new lines by cutting the original line into pieces
    for i in range(len(coords) - 1):
        segment = LineString([coords[i], coords[i + 1]])
        x1, y1 = segment.coords[0]
        x2, y2 = segment.coords[1]

        # Generate a square for the line segment
        new_geometries.append(create_square_from_line(x1, y1, max_length))

    return new_geometries

# --------------------------------------------------
# Helper function to create a square from line coordinates
# --------------------------------------------------
def create_square_from_line(x, y, side_length, angle=0):
    """
    Create a square polygon based on a starting point (x, y), a side length,
    and the angle of the line.
    """
    half_size = side_length / 2
    cos_angle = math.cos(angle)
    sin_angle = math.sin(angle)

    # Define the four corners of the square based on the angle
    square_coords = [
        (x - half_size * cos_angle - half_size * sin_angle, y - half_size * sin_angle + half_size * cos_angle),
        (x + half_size * cos_angle - half_size * sin_angle, y + half_size * sin_angle + half_size * cos_angle),
        (x + half_size * cos_angle + half_size * sin_angle, y + half_size * sin_angle - half_size * cos_angle),
        (x - half_size * cos_angle + half_size * sin_angle, y - half_size * sin_angle - half_size * cos_angle)
    ]

    return Polygon(square_coords)


# --------------------------------------------------
# Function to process and convert the geometries in the GeoPackage
# --------------------------------------------------
def process_obstacles(gpkg_path, output_path="output/all_obstacles_polygon_geometry_only.gpkg", save_csv=False):
    """
    Processes a GeoPackage file to convert points to squares and break lines into small polygons.
    Saves the result to a new GeoPackage and optionally a CSV.
    """
    # Load the GeoPackage file
    gdf_all = gpd.read_file(gpkg_path)

    # Ensure that the data contains the expected geometry column
    if "geometry" not in gdf_all.columns:
        print("⚠️  No geometry column found in the GeoPackage file!")
        return

    # Initialize a list to store the new geometries (all converted to polygons)
    new_geometries = []

    # Process each geometry
    for _, row in gdf_all.iterrows():
        geometry = row['geometry']

        if isinstance(geometry, Point):
            # Convert the point to a square
            new_geometries.append(point_to_square(geometry))

        elif isinstance(geometry, LineString):
            # Break the line into small squares
            new_geometries.extend(line_to_square(geometry, max_length=MAX_LENGTH))

        elif isinstance(geometry, Polygon):
            # Keep the polygon as it is
            new_geometries.append(geometry)

    # Convert the new geometries into a GeoDataFrame
    gdf_new = gpd.GeoDataFrame(gdf_all.drop(columns='geometry'), geometry=new_geometries)

    # Set the CRS (coordinate reference system) to a local UTM CRS (meters)
    gdf_new = gdf_new.set_crs(epsg=3857)

    # Save the new GeoDataFrame to a GeoPackage
    gdf_new.to_file(output_path, driver="GPKG")
    print(f"✔ Saved GeoPackage with refined polygons: {output_path}")

    # If CSV saving is enabled, save the coordinates to CSV
    if save_csv:
        csv_path = os.path.join(os.path.dirname(output_path), "refined_obstacles.csv")

        # Extract coordinates for CSV (storing just the geometry column)
        gdf_new['coords'] = gdf_new['geometry'].apply(lambda geom: geom.representative_point().coords if isinstance(geom, Polygon) else geom.coords)
        gdf_new[['coords']].to_csv(csv_path, index=False)
        print(f"✔ Saved CSV with coordinates: {csv_path}")


# --------------------------------------------------
# Main function to run the whole process
# --------------------------------------------------
def main():
    gpkg_path = "output/all_obstacles.gpkg"  # Path to the input GeoPackage file

    # Process the obstacles and save as both GeoPackage and CSV
    process_obstacles(gpkg_path, save_csv=True)


if __name__ == "__main__":
    main()
