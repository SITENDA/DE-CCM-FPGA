#!/usr/bin/env python3
# ==========================================================================
#  File: plot_keji_obstacles_gpkg_colored.py
#
#  Description:
#      Visualize raw UAV environment with semantic coloring based on
#      feature type (buildings, vegetation, water, etc.).
# ==========================================================================

from pathlib import Path

import geopandas as gpd
import matplotlib.pyplot as plt


# --------------------------------------------------------------------------
# Configuration
# --------------------------------------------------------------------------
GPKG_FILE = Path("all_keji_obstacles.gpkg")
LAYER_NAME = None


# --------------------------------------------------------------------------
# Load obstacle data
# --------------------------------------------------------------------------
def load_obstacles(gpkg_path: Path, layer_name=None):
    if not gpkg_path.exists():
        raise FileNotFoundError(f"GeoPackage not found: {gpkg_path}")

    gdf = gpd.read_file(gpkg_path, layer=layer_name) if layer_name else gpd.read_file(gpkg_path)

    if gdf.empty:
        raise ValueError("No geometries found.")

    return gdf


# --------------------------------------------------------------------------
# Assign colors based on feature type
# --------------------------------------------------------------------------
def assign_colors(gdf):
    """
    Assign colors based on common OSM tags.
    """
    colors = []

    for _, row in gdf.iterrows():
        # Default
        color = "lightgray"

        # Buildings
        if "building" in gdf.columns and row.get("building"):
            color = "#8c8c8c"  # gray

        # Water bodies
        elif ("natural" in gdf.columns and row.get("natural") == "water") or \
             ("water" in gdf.columns and row.get("water")):
            color = "#4da6ff"  # blue

        # Vegetation / green areas
        elif ("landuse" in gdf.columns and row.get("landuse") in ["forest", "grass", "meadow"]) or \
             ("natural" in gdf.columns and row.get("natural") in ["wood", "grassland"]):
            color = "#66cc66"  # green

        # Roads / paved
        elif "highway" in gdf.columns and row.get("highway"):
            color = "#ffcc99"  # light orange

        colors.append(color)

    gdf["plot_color"] = colors
    return gdf


# --------------------------------------------------------------------------
# Plot
# --------------------------------------------------------------------------
def plot_obstacles(gdf, gpkg_path):
    fig, ax = plt.subplots(figsize=(12, 10))

    # Plot each category separately for clean legend handling
    for color in gdf["plot_color"].unique():
        subset = gdf[gdf["plot_color"] == color]
        subset.plot(
            ax=ax,
            facecolor=color,
            edgecolor="black",
            linewidth=0.4,
            alpha=0.85
        )

    # Titles and labels
    ax.set_title(
        "Raw UAV Environment (Search Space): SDUST Qingdao Campus",
        fontsize=14,
        fontweight="bold"
    )
    ax.set_xlabel("X Coordinate")
    ax.set_ylabel("Y Coordinate")

    ax.set_aspect("equal", adjustable="box")
    ax.grid(True, linestyle="--", alpha=0.4)

    # Bounds
    minx, miny, maxx, maxy = gdf.total_bounds
    padx = (maxx - minx) * 0.03
    pady = (maxy - miny) * 0.03
    ax.set_xlim(minx - padx, maxx + padx)
    ax.set_ylim(miny - pady, maxy + pady)

    print(f"Loaded {len(gdf)} geometries")
    print(f"CRS: {gdf.crs}")

    plt.tight_layout()
    plt.show()


# --------------------------------------------------------------------------
# Main
# --------------------------------------------------------------------------
def main():
    gdf = load_obstacles(GPKG_FILE, LAYER_NAME)
    gdf = assign_colors(gdf)
    plot_obstacles(gdf, GPKG_FILE)


if __name__ == "__main__":
    main()