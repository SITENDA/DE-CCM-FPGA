import math
import os
import geopandas as gpd
import pandas as pd
from matplotlib import pyplot as plt
from shapely.geometry import Point
from shapely.affinity import rotate


def translate_to_local_origin(global_gdf, global_start_p, global_target_p, output_dir="output"):
    """
    Finds the global offsets (min_x, min_y) and translates the entire
    mission space so the lowest point is at (0,0). Saves the translated result.
    """

    # 1. Determine Offsets
    all_x = list(global_gdf.geometry.bounds['minx']) + [global_start_p[0], global_target_p[0]]
    all_y = list(global_gdf.geometry.bounds['miny']) + [global_start_p[1], global_target_p[1]]

    offset_x = min(all_x)
    offset_y = min(all_y)

    print(f"--- Translation Analysis ---")
    print(f"Global Offsets: X={offset_x}, Y={offset_y}")

    # 2. Translate Geometries
    gdf_local = global_gdf.copy()
    gdf_local.geometry = global_gdf.geometry.translate(xoff=-offset_x, yoff=-offset_y)

    # 3. Translate Start and Target
    local_start = (global_start_p[0] - offset_x, global_start_p[1] - offset_y)
    local_target = (global_target_p[0] - offset_x, global_target_p[1] - offset_y)

    print(f"Local Start: {local_start[0]:.4f}, {local_start[1]:.4f}")
    print(f"Local Target: {local_target[0]:.4f}, {local_target[1]:.4f}")

    # --- NEW: Save the Translated Geometries ---
    os.makedirs(output_dir, exist_ok=True)

    # We use 'local_origin' in the name to distinguish from 'rotated'
    translated_filename = "mission_space_local_origin.gpkg"
    translated_path = os.path.join(output_dir, translated_filename)

    # Save as GeoPackage
    gdf_local.to_file(translated_path, driver="GPKG")
    print(f"✔ Translated space saved to: {translated_path}")

    # 4. Save Metadata (Crucial for reversing this on the UAV later)
    offsets = {'offset_x': offset_x, 'offset_y': offset_y}
    offset_meta_path = os.path.join(output_dir, "global_offsets.csv")
    pd.DataFrame([offsets]).to_csv(offset_meta_path, index=False)
    print(f"✔ Offset metadata saved to: {offset_meta_path}")

    return gdf_local, local_start, local_target, offset_x, offset_y


def rotate_mission_space(gdf, start_p, target_p, output_dir="output"):
    """
    Rotates the entire mission space so the Start->Target line lies on the X-axis.
    The Target will have the same Y as Start, but a larger X.
    """

    # 2. Calculate the Angle of Rotation
    dx = target_p[0] - start_p[0]
    dy = target_p[1] - start_p[1]

    # current_angle is the angle of the Start->Target vector relative to X-axis
    current_angle_rad = math.atan2(dy, dx)
    current_angle_deg = math.degrees(current_angle_rad)

    # We want to rotate by -current_angle to bring it to 0 degrees
    rotation_angle = -current_angle_deg

    print(f"--- Rotation Analysis ---")
    print(f"Original Vector Angle: {current_angle_deg:.2f}°")
    print(f"Applied Rotation: {rotation_angle:.2f}°")

    # 3. Rotate Obstacle Geometries
    # Origin of rotation is the Start Point
    rotated_geoms = gdf.geometry.rotate(rotation_angle, origin=start_p)

    gdf_rotated = gdf.copy()
    gdf_rotated['geometry'] = rotated_geoms

    # 4. Rotate Start and Target Points for Verification
    start_pt_obj = Point(start_p)
    target_pt_obj = Point(target_p)

    # Start point remains the same (as it is the origin), but we transform it to be sure
    rotated_start = rotate(start_pt_obj, rotation_angle, origin=start_p)
    rotated_target = rotate(target_pt_obj, rotation_angle, origin=start_p)

    new_start = (rotated_start.x, rotated_start.y)
    new_target = (rotated_target.x, rotated_target.y)

    print(f"New Start:  {new_start[0]:.2f}, {new_start[1]:.2f}")
    print(f"New Target: {new_target[0]:.2f}, {new_target[1]:.2f} (Y should match Start)")

    # 5. Save the Rotated Geometries
    os.makedirs(output_dir, exist_ok=True)

    # Create a descriptive filename including the angle
    angle_str = f"rot_{abs(int(rotation_angle))}_deg"
    output_filename = f"mission_space_rotated_{angle_str}.gpkg"
    output_path = os.path.join(output_dir, output_filename)

    gdf_rotated.to_file(output_path, driver="GPKG")

    # 6. Save Metadata (Important for post-processing the final path)
    metadata = {
        'original_start_x': start_p[0],
        'original_start_y': start_p[1],
        'original_target_x': target_p[0],
        'original_target_y': target_p[1],
        'rotation_angle_deg': rotation_angle,
        'new_start_x': new_start[0],
        'new_start_y': new_start[1],
        'new_target_x': new_target[0],
        'new_target_y': new_target[1]
    }

    meta_df = pd.DataFrame([metadata])
    meta_path = os.path.join(output_dir, f"rotation_metadata_{angle_str}.csv")
    meta_df.to_csv(meta_path, index=False)

    print(f"✔ Rotated space saved to: {output_path}")
    print(f"✔ Metadata saved to: {meta_path}")

    return gdf_rotated, new_start, new_target, rotation_angle


def visualize_rotation(gdf_before_rot, gdf_rotated, start_before_rot, target_before_rot, start_rotated, target_rotated):
    """
    Plots the original and rotated spaces side-by-side for verification.
    """
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(20, 8))

    # --- Plot 1: Mission space before rotation ---
    gdf_before_rot.plot(ax=ax1, color='lightgray', edgecolor='gray', alpha=0.5)
    ax1.scatter(*start_before_rot, color='lime', marker='P', s=200, label='Start', edgecolor='black', zorder=5)
    ax1.scatter(*target_before_rot, color='red', marker='X', s=200, label='Target', edgecolor='black', zorder=5)
    # Draw line from start to target
    ax1.plot([start_before_rot[0], target_before_rot[0]], [start_before_rot[1], target_before_rot[1]], 'k--', alpha=0.6, label='Mission Axis')
    ax1.set_title("Original Mission Space (UTM)")
    ax1.legend()
    ax1.grid(True, linestyle=':', alpha=0.6)

    # --- Plot 2: Rotated Space ---
    gdf_rotated.plot(ax=ax2, color='lightblue', edgecolor='blue', alpha=0.5)
    ax2.scatter(*start_rotated, color='lime', marker='P', s=200, label='Start', edgecolor='black', zorder=5)
    ax2.scatter(*target_rotated, color='red', marker='X', s=200, label='Target', edgecolor='black', zorder=5)
    # Draw line from start to target (should be perfectly horizontal)
    ax2.plot([start_rotated[0], target_rotated[0]], [start_rotated[1], target_rotated[1]], 'r--', alpha=0.8, label='Aligned Axis')
    ax2.set_title("Rotated Mission Space (Aligned to X-Axis)")
    ax2.legend()
    ax2.grid(True, linestyle=':', alpha=0.6)

    plt.tight_layout()
    plt.savefig("output/rotation_verification_comparison.png", dpi=300)
    print("✔ Visualization saved to: output/rotation_verification_comparison.png")
    plt.show()


def transform_local_to_global(local_x, local_y, output_dir="output"):
    """
    Converts a local coordinate (from the search space) back to its
    original global coordinate (e.g., UTM or large-scale Mercator).
    """
    # 1. Load Metadata
    # We need the global offsets (ox, oy) and the rotation metadata
    offset_path = os.path.join(output_dir, "global_offsets.csv")

    # Identify the rotation metadata file (it usually has the angle in the name)
    # We look for any file starting with 'rotation_metadata'
    rot_files = [f for f in os.listdir(output_dir) if f.startswith("rotation_metadata")]
    if not rot_files:
        raise FileNotFoundError("Rotation metadata not found in output directory.")
    rot_path = os.path.join(output_dir, rot_files[0])

    df_off = pd.read_csv(offset_path)
    df_rot = pd.read_csv(rot_path)

    # Extract values
    total_ox = df_off['offset_x'].iloc[0]
    total_oy = df_off['offset_y'].iloc[0]

    # Important: The rotation origin was the original start point
    orig_start_x = df_rot['original_start_x'].iloc[0]
    orig_start_y = df_rot['original_start_y'].iloc[0]

    # The angle applied was -current_angle, so to reverse it, we rotate by +current_angle
    # Or simply: use the negative of the stored rotation_angle_deg
    rev_angle_deg = -df_rot['rotation_angle_deg'].iloc[0]
    rev_angle_rad = math.radians(rev_angle_deg)

    # --- STEP A: Reverse Translation (Normalization + Final Shift) ---
    # In your code: total_ox = ox - shift_x
    # To reverse: x_rot = local_x + total_ox
    x_rotated_frame = local_x + total_ox
    y_rotated_frame = local_y + total_oy

    # --- STEP B: Reverse Rotation ---
    # We must rotate the point (x_rotated_frame, y_rotated_frame)
    # around (orig_start_x, orig_start_y)

    # Translate point to origin (rotation center)
    temp_x = x_rotated_frame - orig_start_x
    temp_y = y_rotated_frame - orig_start_y

    # Standard 2D Rotation Matrix application
    # x' = x cos(theta) - y sin(theta)
    # y' = x sin(theta) + y cos(theta)
    global_x = temp_x * math.cos(rev_angle_rad) - temp_y * math.sin(rev_angle_rad)
    global_y = temp_x * math.sin(rev_angle_rad) + temp_y * math.cos(rev_angle_rad)

    # Translate back from origin
    global_x += orig_start_x
    global_y += orig_start_y

    return global_x, global_y


# --- Updated Main to include Visualization ---
def main():
    start_global = (1.33696e7, 4.3006e6)
    target_global = (1.33724e7, 4.3012e6)


    all_obstacles_file_path = "all_keji_obstacles.gpkg"
    output_folder = "output"

    if not os.path.exists(all_obstacles_file_path):
        print(f"❌ Error: Input file not found at {all_obstacles_file_path}")
        return

    # Load original for visualization
    gdf_original = gpd.read_file(all_obstacles_file_path)

    try:

        # STEP 1: Translate to near (0,0)
        gdf_local, start_local, target_local, ox, oy = translate_to_local_origin(
            gdf_original, start_global, target_global
        )

        # Execute Rotation
        gdf_rotated, start_rot, target_rot, angle = rotate_mission_space(
            gdf=gdf_local,
            start_p=start_local,
            target_p=target_local,
            output_dir=output_folder
        )

        # Visualize the result
        visualize_rotation(
            gdf_before_rot=gdf_local,
            gdf_rotated=gdf_rotated,
            start_before_rot=start_local,
            target_before_rot=target_local,
            start_rotated=start_rot,
            target_rotated=target_rot
        )

        # Example: Convert the first point of Indiv #1
        # Let's say Indiv #1 starts at (93.3639, 44.0067)
        lx, ly = 53.9260, 420.5852
        gx, gy = transform_local_to_global(lx, ly)

        print(f"Local: ({lx}, {ly}) -> Global: ({gx:.2f}, {gy:.2f})")
        # This should match your original start_global: (13369600.00, 4300600.00)

    except Exception as e:
        print(f"❌ An error occurred: {e}")

if __name__ == "__main__":
    main()


# --- Translation Analysis ---
# Global Offsets: X=13369546.073984036, Y=4300179.4147978425
# Local Start: 53.9260, 420.5852
# Local Target: 2853.9260, 1020.5852
# ✔ Translated space saved to: output/mission_space_local_origin.gpkg
# ✔ Offset metadata saved to: output/global_offsets.csv
# --- Rotation Analysis ---
# Original Vector Angle: 12.09°
# Applied Rotation: -12.09°
# New Start:  53.93, 420.59
# New Target: 2917.49, 420.59 (Y should match Start)
# ✔ Rotated space saved to: output/mission_space_rotated_rot_12_deg.gpkg
# ✔ Metadata saved to: output/rotation_metadata_rot_12_deg.csv
# ✔ Visualization saved to: output/rotation_verification_comparison.png
# Local: (53.926, 420.5852) -> Global: (12171815.68, 7006455.20)