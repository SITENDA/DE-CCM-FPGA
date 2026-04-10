import osmnx as ox
import geopandas as gpd
import pandas as pd

# --------------------------------------------------
# Proxy settings
# --------------------------------------------------
import os

os.environ["HTTP_PROXY"]  = "http://127.0.0.1:7890"
os.environ["HTTPS_PROXY"] = "http://127.0.0.1:7890"

# --------------------------------------------------
# Area: SDUST campus
# --------------------------------------------------
place_to_traverse = "山东科技大学, 青岛，中国"

# Define the tags and names for the obstacles we want to fetch
features = {
    "building": {
        "tags": {"building": True},
        "name": "Buildings"
    },
    "barrier": {
        "tags": {"barrier": True},
        "name": "Barriers"
    },
    "park": {
        "tags": {"landuse": "park"},
        "name": "Parks"
    },
    "woodland": {
        "tags": {"natural": "wood"},
        "name": "Woodlands"
    },
    "tree": {
        "tags": {"natural": "tree"},
        "name": "Trees"
    },
    "grass": {
        "tags": {"landuse": "grass"},
        "name": "Grasslands"
    },
    "water": {
        "tags": {"natural": "water"},
        "name": "Water"
    },
    "waterway": {
        "tags": {"waterway": True},
        "name": "Waterways"
    }
}

# --------------------------------------------------
# Function to fetch and save obstacle data
# --------------------------------------------------
def fetch_and_save_obstacles(place_name, feature_data, output_dir="output"):
    """
    Fetches obstacle data from OpenStreetMap for the given place name and feature tags.
    Saves the fetched data to both GeoPackage and CSV files, then returns the combined GeoDataFrame.

    :param place_name: The name of the place (e.g., 'SDUST Campus')
    :param feature_data: A dictionary containing feature tags and names for each obstacle type
    :param output_dir: Directory to save the output files (GeoPackage and CSV)
    :return: A combined GeoDataFrame containing all fetched obstacle features
    """
    # Create output directory if it doesn't exist
    os.makedirs(output_dir, exist_ok=True)

    # List to store the fetched GeoDataFrames (features)
    layers = []

    # Fetch features based on the provided tags and names
    for feature in feature_data:
        print(f"\nFetching {feature_data[feature]['name']}...")
        feature_tags = feature_data[feature]['tags']
        feature_name = feature_data[feature]['name']
        feature_gdf = safe_features_from_place(place_name, feature_tags, feature_name)
        if feature_gdf is not None:
            layers.append(feature_gdf)

    # Remove None layers (if no data was fetched)
    layers = [gdf for gdf in layers if gdf is not None]

    # If no features are found, return early
    if len(layers) == 0:
        print("⚠️  No features fetched. Exiting.")
        return None

    # Combine all layers (GeoDataFrames) into one
    gdf_all = gpd.GeoDataFrame(pd.concat(layers, ignore_index=True))

    # Project to a local UTM CRS (meters) for proper units
    gdf_all = gdf_all.to_crs(epsg=3857)

    # Save the GeoDataFrame as a GeoPackage
    gpkg_path = os.path.join(output_dir, "all_obstacles.gpkg")
    gdf_all.to_file(gpkg_path, layer="obstacles", driver="GPKG")
    print(f"✔ Saved GeoPackage: {gpkg_path}")

    # Save the GeoDataFrame as a CSV (only the coordinates and attributes, no geometries)
    csv_path = os.path.join(output_dir, "all_obstacles.csv")
    gdf_all.to_csv(csv_path, index=False)
    print(f"✔ Saved CSV: {csv_path}")

    return gdf_all


# --------------------------------------------------
# Helper: safe feature fetch
# --------------------------------------------------
def safe_features_from_place(place, tags, name):
    try:
        gdf = ox.features_from_place(place, tags=tags)
        if len(gdf) == 0:
            print(f"⚠️  No {name} found.")
            return None
        print(f"✔ {name}: {len(gdf)}")
        return gdf
    except Exception as e:
        print(f"⚠️  {name} skipped ({e})")
        return None
