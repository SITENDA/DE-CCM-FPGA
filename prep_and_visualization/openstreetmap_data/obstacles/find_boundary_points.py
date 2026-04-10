import numpy as np
from shapely import unary_union, Point
import geopandas as gpd

PADDING_AT_BOUNDARY = 50

def find_hexagonal_boundary_points(refined_obstacles):
    """
    Creates a tight boundary around the obstacles.
    Using convex_hull creates the smallest convex polygon containing all obstacles,
    effectively 'cutting the corners' of a standard bounding box.
    """
    # 1. Combine all obstacle geometries into one single geometry
    combined_obstacles = unary_union(refined_obstacles)

    # 2. Generate the convex hull (the 'rubber band' wrap)
    # If you want it even tighter, you could use .envelope for a box
    # or a custom alpha shape for a concave hull.
    tight_boundary = combined_obstacles.convex_hull

    # 3. Optional: Add a small buffer (e.g., 2 meters) so the UAV
    # isn't scraping the very edge of the furthest obstacle
    tight_boundary = tight_boundary.buffer(2)

    return tight_boundary


def find_raw_hexagonal_boundary(gdf, padding=PADDING_AT_BOUNDARY):
    """
    Creates a convex boundary. Because the input GDF has been shifted
    by 'padding', the result of buffer(-padding) will be >= 0.
    """
    if gdf.empty: return None

    combined_raw = gdf.geometry.union_all()
    tight_wrap = combined_raw.convex_hull

    # Expand by padding
    padded_boundary = tight_wrap.buffer(padding, join_style=2)

    # CLAMPING: Explicitly ensure the boundary never reports bounds < 0
    # This acts as a final guard for the np.linspace used in point generation.
    from shapely.geometry import box
    b = padded_boundary.bounds
    clamped_box = box(max(0, b[0]), max(0, b[1]), b[2], b[3])

    return clamped_box


def find_rotated_rectangular_boundary(gdf, padding=PADDING_AT_BOUNDARY):
    """
    Creates a rectangular mission boundary aligned with the rotated X-axis.
    Provides padding to ensure UAV passage around the perimeter.
    """
    if gdf.empty:
        return None

    # 1. Get the total bounds of all obstacles
    # total_bounds returns [minx, miny, maxx, maxy]
    bounds = gdf.total_bounds

    # 2. Create a Polygon from these bounds (The Axis-Aligned Envelope)
    from shapely.geometry import box
    tight_rect = box(*bounds)

    # 3. Apply Padding
    # join_style=2 (MITRE) ensures the corners remain sharp right angles
    # rather than rounded corners, preserving the rectangular shape.
    padded_rect = tight_rect.buffer(padding, join_style=2)

    return padded_rect


def find_boundary_points(refined_obstacles):
    """
    Finds four farthest points from the center of the surrounding boundary to form the inner boundary.
    These points will be used to draw the actual search space boundary for the UAV.
    """
    # Get the bounding box of the obstacle area
    min_x = min([ob.bounds[0] for ob in refined_obstacles])
    max_x = max([ob.bounds[2] for ob in refined_obstacles])
    min_y = min([ob.bounds[1] for ob in refined_obstacles])
    max_y = max([ob.bounds[3] for ob in refined_obstacles])

    # Center of the bounding box
    center_x = (min_x + max_x) / 2
    center_y = (min_y + max_y) / 2

    # List to store the farthest points
    farthest_points = {
        "top_left": None,
        "top_right": None,
        "bottom_left": None,
        "bottom_right": None
    }

    # Loop through all points on the boundary of the bounding box and find the farthest ones
    for x in [min_x, max_x]:
        for y in [min_y, max_y]:
            distance = np.sqrt((x - center_x)**2 + (y - center_y)**2)
            if x == min_x and y == max_y:  # Top left
                farthest_points["top_left"] = (x, y)
            elif x == max_x and y == max_y:  # Top right
                farthest_points["top_right"] = (x, y)
            elif x == min_x and y == min_y:  # Bottom left
                farthest_points["bottom_left"] = (x, y)
            elif x == max_x and y == min_y:  # Bottom right
                farthest_points["bottom_right"] = (x, y)

    return farthest_points



def find_mission_endpoints(gpkg_path, offset_x=8.0):
    """
    Finds Start/Target points based on the localized geometry of the
    outermost obstacles, ensuring they stay within the hexagonal boundary.
    """
    gdf = gpd.read_file(gpkg_path)
    if gdf.empty:
        raise ValueError("The provided GeoPackage is empty.")

    # 1. Identify the Leftmost and Rightmost Obstacles
    leftmost_idx = gdf.geometry.bounds['minx'].idxmin()
    rightmost_idx = gdf.geometry.bounds['maxx'].idxmax()

    obs_left = gdf.iloc[leftmost_idx].geometry
    obs_right = gdf.iloc[rightmost_idx].geometry

    # 2. Extract local bounds
    l_minx, l_miny, l_maxx, l_maxy = obs_left.bounds
    r_minx, r_miny, r_maxx, r_maxy = obs_right.bounds

    # 3. Calculate Points
    start_point = (l_minx - offset_x, (l_miny + l_maxy) / 2)
    target_point = (r_maxx + offset_x, (r_miny + r_maxy) / 2)

    # 4. Safety Verification & Nudge Logic
    mission_hull = find_raw_hexagonal_boundary(gdf)

    # If Start is outside, nudge it 1m inside the hull's leftmost edge
    if not Point(start_point).within(mission_hull):
        print("⚠ Nudging Start point inside hexagonal boundary...")
        start_point = (mission_hull.bounds[0] + 1.0, start_point[1])

    # If Target is outside, nudge it 1m inside the hull's rightmost edge
    if not Point(target_point).within(mission_hull):
        print("⚠ Nudging Target point inside hexagonal boundary...")
        target_point = (mission_hull.bounds[2] - 1.0, target_point[1])

    print(f"✔ Localized Mission Endpoints:")
    print(f"   Start:  X = {start_point[0]:.3f}, Y = {start_point[1]:.3f}")
    print(f"   Target: X = {target_point[0]:.3f}, Y = {target_point[1]:.3f}")

    # --- THE MISSING PIECE ---
    return start_point, target_point

