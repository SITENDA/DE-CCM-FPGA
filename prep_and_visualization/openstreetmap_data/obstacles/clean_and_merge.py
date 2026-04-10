import os
import geopandas as gpd
import pandas as pd
from shapely import unary_union, LineString, Point, MultiPolygon, Polygon


def clean_and_merge_obstacles_from_file(gdf_to_clean_and_merge, min_distance=8.0, output_dir="output"):
    """
    Groups obstacles that are too close and replaces them with their
    combined boundary to ensure the obstacle count strictly decreases.
    """
    if gdf_to_clean_and_merge.empty: return gdf_to_clean_and_merge

    # 1. Create the 'Connection' zones
    # We buffer just enough to make them touch
    expansion_dist = (min_distance / 2.0) + 0.1

    #

    # 2. Dissolve into clusters
    # This is the 'Master Blob' phase
    temp_gdf = gdf_to_clean_and_merge.copy()
    temp_gdf['geometry'] = temp_gdf.geometry.buffer(expansion_dist)

    # unary_union combines everything that overlaps into one MultiPolygon
    merged_union = unary_union(temp_gdf.geometry)

    # 3. Separate the Master Blobs back into individual entities
    if hasattr(merged_union, 'geoms'):
        blobs = list(merged_union.geoms)
    else:
        blobs = [merged_union]

    # 4. Instead of buffering back (which causes splitting),
    # we take the Convex Hull or Simplified footprint of the cluster.
    # This ensures 1 cluster = 1 obstacle.
    final_geoms = []
    for blob in blobs:
        # Option A: Use the hull (safest for pathfinding, count will definitely drop)
        # final_geoms.append(blob.convex_hull)

        # Option B: Shrink it slightly less than we expanded it to prevent 'pinching'
        final_geoms.append(blob.buffer(-(expansion_dist - 0.5), cap_style=1))

    gdf_final = gpd.GeoDataFrame(geometry=final_geoms, crs=gdf_to_clean_and_merge.crs)

    # Final check: remove any empty results
    gdf_final = gdf_final[~gdf_final.is_empty]

    print(f"✔ Original count: {len(gdf_to_clean_and_merge)} | Merged count: {len(gdf_final)}")

    # Save logic...
    dist_str = str(min_distance).replace('.', '_')
    base_name = f"cleaned_merged_obs_dist_{dist_str}m"
    cleaned_file_path = os.path.join(output_dir, f"{base_name}.gpkg")
    gdf_final.to_file(cleaned_file_path, driver="GPKG")

    return gdf_final, cleaned_file_path



def standardize_to_polygons(gdf, buffer_size=1.0):
    """
    Converts Points and LineStrings into Polygons using a buffer.
    """
    standardized_geoms = []

    for geom in gdf.geometry:
        if isinstance(geom, Point) or isinstance(geom, LineString):
            # Creates a polygon around the point or line
            standardized_geoms.append(geom.buffer(buffer_size))
        elif isinstance(geom, (Polygon, MultiPolygon)):
            # Polygons are already polygons!
            standardized_geoms.append(geom)
        else:
            # Catch-all for any other odd types
            standardized_geoms.append(geom)

    gdf_standard = gdf.copy()
    gdf_standard['geometry'] = standardized_geoms
    return gdf_standard

def clean_and_merge_obstacles(gdf_all, min_distance=2.0, output_dir="output"):
    if gdf_all.empty:
        return gdf_all

    print(f"✔ Total obstacles before processing: {len(gdf_all)}")

    # Step 0: Standardize all types to Polygons
    # We use a small buffer (e.g., 0.5m) to give lines/points thickness
    gdf_poly = standardize_to_polygons(gdf_all, buffer_size=0.5)

    # Step 1: Remove holes & Convert to Solid Polygons
    solid_geometries = []
    for geom in gdf_poly.geometry:
        if isinstance(geom, Polygon):
            solid_geometries.append(Polygon(geom.exterior))
        elif isinstance(geom, MultiPolygon):
            parts = [Polygon(p.exterior) for p in geom.geoms if isinstance(p, Polygon)]
            solid_geometries.append(MultiPolygon(parts))
        else:
            solid_geometries.append(geom)

    # Step 2: Merge nearby obstacles (Buffer-and-Dissolve)
    # This is where points/lines now 'fuse' with nearby polygons
    expansion_dist = min_distance / 2
    expanded_geoms = [g.buffer(expansion_dist) for g in solid_geometries]
    merged_geom = unary_union(expanded_geoms)

    # Shrink back down to original footprint
    final_merged = merged_geom.buffer(-expansion_dist)

    # Step 3: Extract individual Polygons
    final_polys = []
    if isinstance(final_merged, Polygon):
        final_polys.append(final_merged)
    elif isinstance(final_merged, MultiPolygon):
        final_polys.extend(list(final_merged.geoms))

    # Step 4: Finalize GeoDataFrame
    gdf_final = gpd.GeoDataFrame(geometry=[p for p in final_polys if p.is_valid and p.area > 0.1])

    if gdf_all.crs:
        gdf_final.crs = gdf_all.crs
    else:
        gdf_final.set_crs(epsg=3857, inplace=True)

    print(f"✔ Total obstacles after polygonization and merging: {len(gdf_final)}")

    # Step 5: Save
    os.makedirs(output_dir, exist_ok=True)
    gdf_final.to_file(os.path.join(output_dir, "cleaned_and_merged_obstacles.gpkg"), driver="GPKG")

    return gdf_final


def remove_fully_contained_obstacles(gdf_all, output_dir="output"):
    """
    Removes obstacles that are fully contained inside other obstacles.
    Prints the number of obstacles before and after filtering.
    Saves the filtered obstacles to GeoPackage and CSV.

    :param gdf_all: GeoDataFrame containing all obstacles.
    :param output_dir: Directory to save the output files (GeoPackage and CSV).
    :return: Filtered GeoDataFrame with obstacles that are not contained inside others.
    """
    # Print the number of obstacles before filtering
    print(f"✔ Total number of obstacles before filtering: {len(gdf_all)}")

    # Create a list to store obstacles that are not fully contained in others
    remaining_obstacles = []

    # Loop through each obstacle and check if it is contained in another obstacle
    for i, geom in enumerate(gdf_all['geometry']):
        is_contained = False

        # If the obstacle is a polygon, check if it is contained within any other polygon
        if isinstance(geom, Polygon):
            for j, other_geom in enumerate(gdf_all['geometry']):
                if i != j and isinstance(other_geom, Polygon):
                    # Check if this obstacle is fully contained within another obstacle
                    if other_geom.contains(geom):
                        is_contained = True
                        break

        if not is_contained:
            remaining_obstacles.append(geom)

    # Create a new GeoDataFrame with the remaining obstacles
    gdf_cleaned = gpd.GeoDataFrame(geometry=remaining_obstacles)

    # Print the number of obstacles after filtering
    print(f"✔ Total number of obstacles after filtering: {len(gdf_cleaned)}")

    # Ensure the output directory exists
    os.makedirs(output_dir, exist_ok=True)

    # Save the filtered obstacles to a GeoPackage
    gpkg_path = os.path.join(output_dir, "cleaned_obstacles.gpkg")
    gdf_cleaned.to_file(gpkg_path, layer="obstacles", driver="GPKG")
    print(f"✔ Saved GeoPackage: {gpkg_path}")

    # Save the filtered obstacles to CSV (only the coordinates, no geometries)
    csv_path = os.path.join(output_dir, "cleaned_obstacles.csv")
    gdf_cleaned.to_csv(csv_path, index=False)
    print(f"✔ Saved CSV: {csv_path}")

    return gdf_cleaned


