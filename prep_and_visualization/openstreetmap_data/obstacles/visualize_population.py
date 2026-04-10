import numpy as np
import pandas as pd
import geopandas as gpd
import matplotlib.pyplot as plt
from shapely.geometry import Polygon, LineString, Point
import matplotlib.cm as cm

from visibility_graph import start_global, target_global

def load_axis_slices(csv_path):
    """
    Load DIM_LOC.CSV or ROW_LOC.CSV
    """
    df = pd.read_csv(csv_path)
    return df


def visualize_obstacles_from_csv(csv_path,
                                 start_p=None,
                                 target_p=None,
                                 buffer_distance=2.0,
                                 show_forbidden=True):
    """
    Reconstruct geometries from OBS_REC.CSV and visualize search space.
    """

    # ---------------------------------------------------------
    # 1️⃣ Load CSV
    # ---------------------------------------------------------
    df = pd.read_csv(csv_path)

    geometries = []

    # ---------------------------------------------------------
    # 2️⃣ Group by geom_id
    # ---------------------------------------------------------
    for geom_id, group in df.groupby("geom_id"):

        geom_type = int(group["geom_type"].iloc[0])

        # Sort by vertex_id to preserve order
        group = group.sort_values("vertex_id")

        coords = list(zip(group["x"], group["y"]))

        if geom_type == 0:  # Polygon
            geometries.append(Polygon(coords))

        elif geom_type == 1:  # LineString
            geometries.append(LineString(coords))

        elif geom_type == 2:  # Point
            geometries.append(Point(coords[0]))

    gdf_obstacles = gpd.GeoDataFrame(geometry=geometries)

    # ---------------------------------------------------------
    # 3️⃣ Visualization
    # ---------------------------------------------------------
    fig, ax = plt.subplots(figsize=(18, 9))

    # Obstacles
    gdf_obstacles.plot(
        ax=ax,
        color="lightgray",
        edgecolor="black",
        alpha=0.7
    )

    # Optional forbidden buffer visualization
    if show_forbidden:
        forbidden_viz = gdf_obstacles.geometry.buffer(buffer_distance).union_all()
        gpd.GeoSeries([forbidden_viz]).boundary.plot(
            ax=ax,
            color="red",
            linewidth=1,
            linestyle=":",
            alpha=0.5
        )

    # Start / Target
    if start_p is not None:
        ax.scatter(start_p[0], start_p[1],
                   color="lime",
                   marker="P",
                   s=250,
                   edgecolor="black",
                   zorder=5)

    if target_p is not None:
        ax.scatter(target_p[0], target_p[1],
                   color="magenta",
                   marker="X",
                   s=250,
                   edgecolor="black",
                   zorder=5)

    ax.set_title(
        f"Reconstructed Obstacles\n"
        f"Total Geometries: {len(gdf_obstacles)}"
    )

    ax.set_aspect("equal")
    plt.tight_layout()
    plt.show()

    return gdf_obstacles


def load_rotation_metadata(meta_path):
    """
    Parse ROTATION_METADATA.meta file (INI-style format)
    """

    metadata = {}
    current_section = None

    with open(meta_path, "r") as f:
        for line in f:
            line = line.strip()

            if not line:
                continue

            # Section header
            if line.startswith("[") and line.endswith("]"):
                current_section = line[1:-1]
                metadata[current_section] = {}
                continue

            # Key=value
            if "=" in line and current_section is not None:
                key, value = line.split("=")
                metadata[current_section][key.strip()] = float(value.strip())

    return metadata


def visualize_rotated_search_space(rotated_csv_path,
                                    metadata_path,
                                    buffer_distance=2.0,
                                    show_forbidden=True):
    """
    Visualize rotated mission space using rotated CSV + metadata.
    """

    metadata = load_rotation_metadata(metadata_path)

    new_start = (
        metadata["ROTATED"]["start_x"],
        metadata["ROTATED"]["start_y"]
    )

    new_target = (
        metadata["ROTATED"]["target_x"],
        metadata["ROTATED"]["target_y"]
    )

    print("Rotated Start:", new_start)
    print("Rotated Target:", new_target)

    return visualize_obstacles_from_csv(
        rotated_csv_path,
        start_p=new_start,
        target_p=new_target,
        buffer_distance=buffer_distance,
        show_forbidden=show_forbidden
    )


def load_translation_metadata(meta_path):
    """
    Parse LOC.MET file (INI-style format).
    """

    metadata = {}
    current_section = None

    with open(meta_path, "r") as f:
        for line in f:
            line = line.strip()

            if not line:
                continue

            # Section header
            if line.startswith("[") and line.endswith("]"):
                current_section = line[1:-1]
                metadata[current_section] = {}
                continue

            # Key=value
            if "=" in line and current_section is not None:
                key, value = line.split("=")
                metadata[current_section][key.strip()] = float(value.strip())

    return metadata

def visualize_local_search_space(local_csv_path,
                                  local_meta_path,
                                  dim_csv_path=None,
                                  row_csv_path=None,
                                  buffer_distance=2.0,
                                  show_forbidden=True):
    """
    Visualize translated (local origin) mission space
    including dimension and row slices.
    """

    metadata = load_translation_metadata(local_meta_path)

    local_start = (
        metadata["LOCAL"]["start_x"],
        metadata["LOCAL"]["start_y"]
    )

    local_target = (
        metadata["LOCAL"]["target_x"],
        metadata["LOCAL"]["target_y"]
    )

    print("Local Start:", local_start)
    print("Local Target:", local_target)

    # ---------------------------------------------------------
    # Base obstacle plot
    # ---------------------------------------------------------
    gdf = visualize_obstacles_from_csv(
        local_csv_path,
        start_p=local_start,
        target_p=local_target,
        buffer_distance=buffer_distance,
        show_forbidden=show_forbidden
    )

    ax = plt.gca()

    # Initialize safely
    df_dims = None
    df_rows = None

    # ---------------------------------------------------------
    # Plot Vertical Dimension Lines
    # ---------------------------------------------------------
    if dim_csv_path is not None:
        df_dims = load_axis_slices(dim_csv_path)

        for _, row in df_dims.iterrows():
            ax.axvline(x=row["min"],
                       color="teal",
                       linestyle="--",
                       linewidth=1,
                       alpha=0.5)

        # Draw last boundary
        ax.axvline(x=df_dims["max"].iloc[-1],
                   color="teal",
                   linestyle="--",
                   linewidth=1,
                   alpha=0.5)

    # ---------------------------------------------------------
    # Plot Horizontal Row Lines
    # ---------------------------------------------------------
    if row_csv_path is not None:
        df_rows = load_axis_slices(row_csv_path)

        for _, row in df_rows.iterrows():
            ax.axhline(y=row["min"],
                       color="purple",
                       linestyle="--",
                       linewidth=1,
                       alpha=0.5)

        # Draw top boundary
        ax.axhline(y=df_rows["max"].iloc[0],
                   color="purple",
                   linestyle="--",
                   linewidth=1,
                   alpha=0.5)

    # ---------------------------------------------------------
    # Title
    # ---------------------------------------------------------
    num_dims = len(df_dims) if df_dims is not None else 0
    num_rows = len(df_rows) if df_rows is not None else 0

    ax.set_title(
        f"LOCAL ORIGIN SEARCH SPACE\n"
        f"Geometries: {len(gdf)} | "
        f"Dimensions: {num_dims} | "
        f"Rows: {num_rows}"
    )

    ax.set_aspect("equal")
    plt.tight_layout()
    plt.show()

    return gdf




def visualize_final_waypoints(local_csv_path,
                              waypoints_csv_path,
                              local_meta_path=None,
                              dim_csv_path=None,
                              row_csv_path=None,
                              buffer_distance=2.0,
                              show_forbidden=True):
    """
    Plot:
        - Obstacles (local space)
        - Final waypoints (FIN_WPTS.csv)
        - Optional dimension / row slices
        - Optional start / target
    """

    # ---------------------------------------------------------
    # 1️⃣ Load Obstacles
    # ---------------------------------------------------------
    df_obs = pd.read_csv(local_csv_path)

    geometries = []

    for geom_id, group in df_obs.groupby("geom_id"):

        geom_type = int(group["geom_type"].iloc[0])
        group = group.sort_values("vertex_id")
        coords = list(zip(group["x"], group["y"]))

        if geom_type == 0:
            geometries.append(Polygon(coords))
        elif geom_type == 1:
            geometries.append(LineString(coords))
        elif geom_type == 2:
            geometries.append(Point(coords[0]))

    gdf_obstacles = gpd.GeoDataFrame(geometry=geometries)

    # ---------------------------------------------------------
    # 2️⃣ Load Waypoints
    # ---------------------------------------------------------
    df_wpts = pd.read_csv(waypoints_csv_path)

    # ---------------------------------------------------------
    # 3️⃣ Create Figure
    # ---------------------------------------------------------
    fig, ax = plt.subplots(figsize=(18, 9))

    # Obstacles
    gdf_obstacles.plot(
        ax=ax,
        color="lightgray",
        edgecolor="black",
        alpha=0.7
    )

    # Forbidden zone
    if show_forbidden:
        forbidden = gdf_obstacles.geometry.buffer(buffer_distance).union_all()
        gpd.GeoSeries([forbidden]).boundary.plot(
            ax=ax,
            color="red",
            linewidth=1,
            linestyle=":",
            alpha=0.4
        )

    # ---------------------------------------------------------
    # 4️⃣ Plot Waypoints (color by dimension)
    # ---------------------------------------------------------
    if "dimension_id" in df_wpts.columns:
        color_values = df_wpts["dimension_id"]
    else:
        color_values = None

    scatter = ax.scatter(
        df_wpts["x_0"],
        df_wpts["y_0"],
        c=color_values,
        cmap="viridis",
        s=35,
        edgecolor="black",
        linewidth=0.4,
        zorder=6
    )

    if color_values is not None:
        plt.colorbar(scatter, ax=ax, label="Dimension ID")

    plt.colorbar(scatter, ax=ax, label="Dimension ID")

    # ---------------------------------------------------------
    # 5️⃣ Optional Start / Target
    # ---------------------------------------------------------
    if local_meta_path is not None:
        metadata = load_translation_metadata(local_meta_path)

        local_start = (
            metadata["LOCAL"]["start_x"],
            metadata["LOCAL"]["start_y"]
        )

        local_target = (
            metadata["LOCAL"]["target_x"],
            metadata["LOCAL"]["target_y"]
        )

        ax.scatter(*local_start,
                   color="lime",
                   marker="P",
                   s=250,
                   edgecolor="black",
                   zorder=6)

        ax.scatter(*local_target,
                   color="magenta",
                   marker="X",
                   s=250,
                   edgecolor="black",
                   zorder=6)

    # ---------------------------------------------------------
    # 6️⃣ Optional Dimension Lines
    # ---------------------------------------------------------
    if dim_csv_path is not None:
        df_dims = load_axis_slices(dim_csv_path)

        for _, row in df_dims.iterrows():
            ax.axvline(x=row["min"],
                       color="teal",
                       linestyle="--",
                       linewidth=0.8,
                       alpha=0.4)

        ax.axvline(x=df_dims["max"].iloc[-1],
                   color="teal",
                   linestyle="--",
                   linewidth=0.8,
                   alpha=0.4)

    # ---------------------------------------------------------
    # 7️⃣ Optional Row Lines
    # ---------------------------------------------------------
    if row_csv_path is not None:
        df_rows = load_axis_slices(row_csv_path)

        for _, row in df_rows.iterrows():
            ax.axhline(y=row["min"],
                       color="purple",
                       linestyle="--",
                       linewidth=0.8,
                       alpha=0.4)

        ax.axhline(y=df_rows["max"].iloc[0],
                   color="purple",
                   linestyle="--",
                   linewidth=0.8,
                   alpha=0.4)

    # ---------------------------------------------------------
    # 8️⃣ Final Styling
    # ---------------------------------------------------------
    ax.set_title(
        f"FINAL WAYPOINTS VISUALIZATION\n"
        f"Obstacles: {len(gdf_obstacles)} | "
        f"Waypoints: {len(df_wpts)}"
    )

    ax.set_aspect("equal")
    plt.tight_layout()
    plt.show()

    return df_wpts


# def visualize_individuals_paths_by_category(
#         obstacles_csv_path,
#         visualization_csv_path,
#         all_waypoints_csv_path,
#         local_meta_path=None,
#         dim_csv_path=None,
#         max_individuals_per_category=5):
#     import pandas as pd
#     import numpy as np
#     import matplotlib.pyplot as plt
#     import matplotlib.cm as cm
#     import geopandas as gpd
#     from shapely.geometry import Polygon, LineString, Point
#
#     # 1. Load Data
#     df_inds = pd.read_csv(visualization_csv_path)
#     df_waypoints = pd.read_csv(all_waypoints_csv_path)
#     df_obs = pd.read_csv(obstacles_csv_path)
#
#     # 2. Waypoint Lookup
#     df_waypoints['lookup'] = df_waypoints['dimension_id'].astype(str) + "_" + df_waypoints['local_id'].astype(str)
#     waypoint_map = df_waypoints.set_index('lookup')[['x', 'y']].to_dict('index')
#
#     df_inds['lookup'] = df_inds['dimension'].astype(str) + "_" + df_inds['location'].astype(str)
#     df_inds['x'] = df_inds['lookup'].map(lambda k: waypoint_map.get(k, {}).get('x', np.nan))
#     df_inds['y'] = df_inds['lookup'].map(lambda k: waypoint_map.get(k, {}).get('y', np.nan))
#     df_inds = df_inds.dropna(subset=['x', 'y'])
#
#     # 3. Process Obstacles
#     geometries = []
#     for _, group in df_obs.groupby("geom_id"):
#         geom_type = int(group["geom_type"].iloc[0])
#         coords = list(zip(group.sort_values("vertex_id")["x"], group.sort_values("vertex_id")["y"]))
#         if geom_type == 0:
#             geometries.append(Polygon(coords))
#         elif geom_type == 1:
#             geometries.append(LineString(coords))
#         else:
#             geometries.append(Point(coords[0]))
#     gdf_obstacles = gpd.GeoDataFrame(geometry=geometries)
#
#     # 4. Setup Split Plot (1 Row, 2 Columns)
#     # We only plot PARENT and TRIAL as requested
#     plot_cats = ["PARENT", "TRIAL"]
#     fig, axes = plt.subplots(1, 2, figsize=(24, 10), sharex=True, sharey=True)
#
#     # Load metadata once for start/target
#     metadata = load_translation_metadata(local_meta_path) if local_meta_path else None
#     df_dims = pd.read_csv(dim_csv_path) if dim_csv_path else None
#
#     for ax, category in zip(axes, plot_cats):
#         # --- Plot Background (Obstacles & Dimensions) ---
#         gdf_obstacles.plot(ax=ax, color="lightgray", edgecolor="black", alpha=0.4, zorder=1)
#
#         # 1️⃣ NEW: Plot ALL waypoints in the search space as a background "mesh"
#         ax.scatter(
#             df_waypoints['x'],
#             df_waypoints['y'],
#             s=2,  # Very small size
#             color='gray',
#             alpha=0.15,  # Very faint
#             label='Search Space Nodes',
#             zorder=2
#         )
#
#         if df_dims is not None:
#             for x_val in df_dims["min"]:
#                 ax.axvline(x=x_val, color="teal", linestyle="--", linewidth=0.8, alpha=0.3, zorder=2)
#
#         # --- Plot Individuals for this category ---
#         df_cat = df_inds[df_inds['category'] == category]
#         unique_ids = df_cat['individual_id'].unique()[:max_individuals_per_category]
#
#         for ind_id in unique_ids:
#             subset = df_cat[df_cat['individual_id'] == ind_id].sort_values('hop_index')
#             if subset.empty: continue
#
#             # Gradient path based on dimension
#             norm = plt.Normalize(subset['dimension'].min(), subset['dimension'].max())
#
#             for i in range(len(subset) - 1):
#                 # Color segments by dimension progress
#                 seg_color = cm.viridis(norm(subset['dimension'].iloc[i]))
#                 ax.plot(subset['x'].iloc[i:i + 2], subset['y'].iloc[i:i + 2],
#                         color=seg_color, linewidth=2, zorder=4, alpha=0.8)
#
#             # Scatter points to show waypoints
#             ax.scatter(subset['x'], subset['y'], s=15, color='black', alpha=0.3, zorder=5)
#
#         # --- Start / Target Icons ---
#         if metadata:
#             ax.scatter(metadata["LOCAL"]["start_x"], metadata["LOCAL"]["start_y"],
#                        color="lime", marker="P", s=200, edgecolor="black", label="Start", zorder=10)
#             ax.scatter(metadata["LOCAL"]["target_x"], metadata["LOCAL"]["target_y"],
#                        color="magenta", marker="X", s=200, edgecolor="black", label="Target", zorder=10)
#
#         # Formatting
#         ax.set_title(f"{category} POPULATION", fontsize=16, fontweight='bold')
#         ax.set_xlabel("X (m)")
#         ax.set_aspect("equal")
#         ax.grid(True, which='both', linestyle=':', alpha=0.5)
#
#     axes[0].set_ylabel("Y (m)")
#
#     # Add a global Colorbar for dimensions
#     sm = plt.cm.ScalarMappable(cmap=cm.viridis, norm=plt.Normalize(vmin=0, vmax=df_inds['dimension'].max()))
#     cbar = fig.colorbar(sm, ax=axes, orientation='vertical', fraction=0.02, pad=0.04)
#     cbar.set_label('Dimension Index (Progress)', fontsize=12)
#
#     plt.suptitle(f"FPGA Differential Evolution: Population Comparison (Top {max_individuals_per_category} inds)",
#                  fontsize=20)
#     plt.tight_layout(rect=(0, 0.03, 1, 0.95))
#     plt.show()


def visualize_individuals_paths_by_category(
        obstacles_csv_path,
        visualization_csv_path,
        all_waypoints_csv_path,
        local_meta_path=None,
        dim_csv_path=None,
        max_individuals_per_category=5):
    import pandas as pd
    import numpy as np
    import matplotlib.pyplot as plt
    import matplotlib.cm as cm
    import geopandas as gpd
    from shapely.geometry import Polygon, LineString, Point

    # 1. Load Data
    df_inds = pd.read_csv(visualization_csv_path)
    df_waypoints = pd.read_csv(all_waypoints_csv_path)
    df_obs = pd.read_csv(obstacles_csv_path)

    # 2. Waypoint Lookup - THE CRITICAL FIX
    df_waypoints['lookup'] = df_waypoints['dimension_id'].astype(str) + "_" + df_waypoints['local_id'].astype(str)

    # DROP DUPLICATES: This prevents the ValueError by ensuring
    # every lookup key ("0_1", "0_2", etc.) exists exactly once.
    df_waypoints = df_waypoints.drop_duplicates(subset=['lookup'], keep='first')

    waypoint_map = df_waypoints.set_index('lookup')[['x', 'y']].to_dict('index')

    df_inds['lookup'] = df_inds['dimension'].astype(str) + "_" + df_inds['location'].astype(str)
    df_inds['x'] = df_inds['lookup'].map(lambda k: waypoint_map.get(k, {}).get('x', np.nan))
    df_inds['y'] = df_inds['lookup'].map(lambda k: waypoint_map.get(k, {}).get('y', np.nan))
    df_inds = df_inds.dropna(subset=['x', 'y'])

    # 3. Process Obstacles
    geometries = []
    for _, group in df_obs.groupby("geom_id"):
        geom_type = int(group["geom_type"].iloc[0])
        coords = list(zip(group.sort_values("vertex_id")["x"], group.sort_values("vertex_id")["y"]))
        if geom_type == 0:
            geometries.append(Polygon(coords))
        elif geom_type == 1:
            geometries.append(LineString(coords))
        else:
            geometries.append(Point(coords[0]))
    gdf_obstacles = gpd.GeoDataFrame(geometry=geometries)

    # 4. Setup Plot
    plot_cats = ["PARENT", "TRIAL"]
    fig, axes = plt.subplots(1, 2, figsize=(24, 10), sharex=True, sharey=True)

    metadata = load_translation_metadata(local_meta_path) if local_meta_path else None
    df_dims = pd.read_csv(dim_csv_path) if dim_csv_path else None

    for ax, category in zip(axes, plot_cats):
        gdf_obstacles.plot(ax=ax, color="lightgray", edgecolor="black", alpha=0.4, zorder=1)

        # Plot search space mesh
        ax.scatter(df_waypoints['x'], df_waypoints['y'], s=2, color='gray', alpha=0.15, zorder=2)

        # Draw vertical dimension boundaries (updated column name: min_x)
        if df_dims is not None:
            col = "min_x" if "min_x" in df_dims.columns else "min"
            for x_val in df_dims[col]:
                ax.axvline(x=x_val, color="teal", linestyle="--", linewidth=0.8, alpha=0.3, zorder=2)

        # Plot paths
        df_cat = df_inds[df_inds['category'] == category]
        unique_ids = df_cat['individual_id'].unique()[:max_individuals_per_category]

        for ind_id in unique_ids:
            subset = df_cat[df_cat['individual_id'] == ind_id].sort_values('hop_index')
            if subset.empty: continue

            norm = plt.Normalize(subset['dimension'].min(), subset['dimension'].max())
            for i in range(len(subset) - 1):
                seg_color = cm.viridis(norm(subset['dimension'].iloc[i]))
                ax.plot(subset['x'].iloc[i:i + 2], subset['y'].iloc[i:i + 2],
                        color=seg_color, linewidth=2, zorder=4, alpha=0.8)

            ax.scatter(subset['x'], subset['y'], s=15, color='black', alpha=0.3, zorder=5)

        if metadata:
            ax.scatter(metadata["LOCAL"]["start_x"], metadata["LOCAL"]["start_y"],
                       color="lime", marker="P", s=200, edgecolor="black", label="Start", zorder=10)
            ax.scatter(metadata["LOCAL"]["target_x"], metadata["LOCAL"]["target_y"],
                       color="magenta", marker="X", s=200, edgecolor="black", label="Target", zorder=10)

        ax.set_title(f"{category} POPULATION", fontsize=16, fontweight='bold')
        ax.set_xlabel("X (m)")
        ax.set_aspect("equal")

    axes[0].set_ylabel("Y (m)")
    sm = plt.cm.ScalarMappable(cmap=cm.viridis, norm=plt.Normalize(vmin=0, vmax=df_inds['dimension'].max()))
    fig.colorbar(sm, ax=axes, orientation='vertical', fraction=0.02, pad=0.04).set_label('Progress')

    plt.suptitle(f"Top {max_individuals_per_category} Individuals", fontsize=20)
    plt.show()





def visualize_all_waypoints(local_csv_path,
                            all_wpts_csv_path,
                            dim_csv_path,
                            local_meta_path=None):
    """
    Plots:
        - Local Obstacles (gray polygons)
        - Adaptive Dimensions (teal vertical dashed lines)
        - Corner Waypoints (blue)
        - Poisson Filler Waypoints (red)
    """
    # 1️⃣ Load Obstacles
    df_obs = pd.read_csv(local_csv_path)
    geometries = []
    for geom_id, group in df_obs.groupby("geom_id"):
        geom_type = int(group["geom_type"].iloc[0])
        group = group.sort_values("vertex_id")
        coords = list(zip(group["x"], group["y"]))
        if geom_type == 0 and len(coords) >= 3:
            geometries.append(Polygon(coords))
        elif geom_type == 1:
            geometries.append(LineString(coords))
        else:
            geometries.append(Point(coords[0]))
    gdf_obstacles = gpd.GeoDataFrame(geometry=geometries)

    # 2️⃣ Load All Waypoints
    df_all = pd.read_csv(all_wpts_csv_path)

    # 3️⃣ Load Adaptive Dimensions
    df_dims = pd.read_csv(dim_csv_path)

    # 4️⃣ Create Figure
    fig, ax = plt.subplots(figsize=(20, 10))

    # 5️⃣ Plot Adaptive Dimensions (Teal dashed lines)
    for _, row in df_dims.iterrows():
        ax.axvline(x=row["min"], color="teal", linestyle="--", linewidth=1.0, alpha=0.5, zorder=1)
    # Plot final boundary
    if not df_dims.empty:
        ax.axvline(x=df_dims["max"].iloc[-1], color="teal", linestyle="--", linewidth=1.0, alpha=0.5, zorder=1)

    # 6️⃣ Plot Obstacles
    gdf_obstacles.plot(ax=ax, color="lightgray", edgecolor="black", alpha=0.6, zorder=2)

    # 7️⃣ Plot ALL Waypoints
    # We distinguish based on whether a local_id corresponds to a corner or not.
    # Note: If your Poisson sampler doesn't explicitly mark corners,
    # you might need to cross-reference with CNR_LOC.CSV.

    # Assuming filler points are added *after* corners, but this requires
    # knowing corner counts. Without that, we plot all in one color to show density.

    scatter = ax.scatter(
        df_all["x"],
        df_all["y"],
        c="blue",  # Color all waypoints blue to show total exploration space
        s=15,
        alpha=0.6,
        edgecolor="none",
        zorder=5,
        label="All Waypoints (Corners + Poisson)"
    )

    # 8️⃣ Plot Start/Target
    if local_meta_path is not None:
        metadata = load_translation_metadata(local_meta_path)
        ax.scatter(metadata["LOCAL"]["start_x"], metadata["LOCAL"]["start_y"],
                   color="lime", marker="P", s=250, edgecolor="black", label="Start", zorder=10)
        ax.scatter(metadata["LOCAL"]["target_x"], metadata["LOCAL"]["target_y"],
                   color="magenta", marker="X", s=250, edgecolor="black", label="Target", zorder=10)

    # Final Styling
    ax.set_title(
        f"ADAPTIVE SEARCH SPACE\nTotal Waypoints: {len(df_all)} | Slices: {len(df_dims)}")
    ax.set_aspect("equal")
    ax.set_xlabel("Local X (meters)")
    ax.set_ylabel("Local Y (meters)")
    ax.legend(loc="upper right")

    plt.tight_layout()
    plt.show()


def transform_gdf_to_local(gdf, rotated_meta_path, local_meta_path):
    """
    Applies Rotation and Translation to a GDF to match the FPGA's local space.
    """
    rot_meta = load_rotation_metadata(rotated_meta_path)
    loc_meta = load_translation_metadata(local_meta_path)

    # 1. Rotate around the original start point
    # Based on your file: [ORIGINAL] start_x/y is the anchor
    angle_deg = rot_meta["ROTATION"]["angle_deg"]
    origin_x = rot_meta["ORIGINAL"]["start_x"]
    origin_y = rot_meta["ORIGINAL"]["start_y"]

    gdf_transformed = gdf.copy()
    # Apply rotation. We use -angle_deg to match the transformation applied to the waypoints
    gdf_transformed.geometry = gdf_transformed.geometry.rotate(
        angle_deg,
        origin=(origin_x, origin_y),
        use_radians=False
    )

    # 2. Translate to Local Origin
    # Based on your file: [TRANSLATION] offset_x/y
    # Important: Translation in your FPGA logic usually works as (Coord - Offset).
    # Therefore, we use negative offsets here.
    off_x = -loc_meta["TRANSLATION"]["offset_x"]
    off_y = -loc_meta["TRANSLATION"]["offset_y"]

    gdf_transformed.geometry = gdf_transformed.geometry.translate(xoff=off_x, yoff=off_y)

    return gdf_transformed


def visualize_waypoints_with_original_gpkg(
        gpkg_path,
        waypoints_csv_path,
        rotated_meta_path,
        local_meta_path,
        dim_csv_path=None,
        row_csv_path=None,
        buffer_distance=2.0
):
    """
    Plots original GPKG obstacles (transformed) alongside FPGA waypoints.
    """
    # 1. Load Data
    gdf_raw = gpd.read_file(gpkg_path)
    df_wpts = pd.read_csv(waypoints_csv_path)

    # 2. Transform Raw Obstacles to Local Space
    gdf_local_obs = transform_gdf_to_local(gdf_raw, rotated_meta_path, local_meta_path)

    # 3. Setup Plot
    fig, ax = plt.subplots(figsize=(18, 9))

    # Plot Original (Now Localized) Obstacles
    gdf_local_obs.plot(ax=ax, color="lightgray", edgecolor="black", alpha=0.5, label="Original GPKG")

    # Plot Forbidden Buffer
    forbidden = gdf_local_obs.geometry.buffer(buffer_distance).union_all()
    gpd.GeoSeries([forbidden]).boundary.plot(ax=ax, color="red", linewidth=1, linestyle=":", alpha=0.4)

    # 4. Plot Waypoints
    scatter = ax.scatter(
        df_wpts["x_0"], df_wpts["y_0"],
        c=df_wpts["dimension_id"] if "dimension_id" in df_wpts.columns else None,
        cmap="viridis", s=35, edgecolor="black", zorder=6
    )

    # 5. Add Start/Target markers from Metadata
    loc_meta = load_translation_metadata(local_meta_path)
    ax.scatter(loc_meta["LOCAL"]["start_x"], loc_meta["LOCAL"]["start_y"],
               color="lime", marker="P", s=200, zorder=7, label="Start")
    ax.scatter(loc_meta["LOCAL"]["target_x"], loc_meta["LOCAL"]["target_y"],
               color="magenta", marker="X", s=200, zorder=7, label="Target")

    # Finalize
    plt.colorbar(scatter, label="Dimension ID")
    ax.set_title("FPGA Waypoints vs. Original GPKG Obstacles (Transformed to Local Space)")
    ax.set_aspect("equal")
    plt.show()


def visualize_single_population_layer(
        obstacles_csv_path,
        visualization_csv_path,
        all_waypoints_csv_path,
        local_meta_path=None,
        dim_csv_path=None,
        category_to_plot="PARENT",
        max_individuals=10):
    import pandas as pd
    import numpy as np
    import matplotlib.pyplot as plt
    import matplotlib.cm as cm
    import geopandas as gpd
    from shapely.geometry import Polygon, LineString, Point

    # 1. Load Data
    df_inds = pd.read_csv(visualization_csv_path)
    df_waypoints = pd.read_csv(all_waypoints_csv_path)
    df_obs = pd.read_csv(obstacles_csv_path)

    # 2. Waypoint Lookup (Unique check included)
    df_waypoints['lookup'] = df_waypoints['dimension_id'].astype(str) + "_" + df_waypoints['local_id'].astype(str)
    df_waypoints = df_waypoints.drop_duplicates(subset=['lookup'], keep='first')
    waypoint_map = df_waypoints.set_index('lookup')[['x', 'y']].to_dict('index')

    # Map path coordinates
    df_inds['lookup'] = df_inds['dimension'].astype(str) + "_" + df_inds['location'].astype(str)
    df_inds['x'] = df_inds['lookup'].map(lambda k: waypoint_map.get(k, {}).get('x', np.nan))
    df_inds['y'] = df_inds['lookup'].map(lambda k: waypoint_map.get(k, {}).get('y', np.nan))
    df_inds = df_inds.dropna(subset=['x', 'y'])

    # 3. Process Obstacle Geometries
    geometries = []
    for _, group in df_obs.groupby("geom_id"):
        geom_type = int(group["geom_type"].iloc[0])
        coords = list(zip(group.sort_values("vertex_id")["x"], group.sort_values("vertex_id")["y"]))
        if geom_type == 0:
            geometries.append(Polygon(coords))
        elif geom_type == 1:
            geometries.append(LineString(coords))
        else:
            geometries.append(Point(coords[0]))
    gdf_obstacles = gpd.GeoDataFrame(geometry=geometries)

    # 4. Setup Single Plot
    fig, ax = plt.subplots(figsize=(16, 10))

    # --- Layer 1: Obstacles ---
    gdf_obstacles.plot(ax=ax, color="lightgray", edgecolor="black", alpha=0.3, zorder=1)

    # --- Layer 2: ENTIRE Search Space (All Waypoints) ---
    ax.scatter(
        df_waypoints['x'],
        df_waypoints['y'],
        s=5,
        color='royalblue',
        alpha=0.2,
        label='Global Search Space Nodes',
        zorder=2
    )

    # --- Layer 3: Dimension Boundaries ---
    if dim_csv_path:
        df_dims = pd.read_csv(dim_csv_path)
        col = "min_x" if "min_x" in df_dims.columns else "min_val"
        for x_val in df_dims[col]:
            ax.axvline(x=x_val, color="teal", linestyle=":", linewidth=1, alpha=0.4, zorder=3)

    # --- Layer 4: Individual Paths ---
    df_cat = df_inds[df_inds['category'] == category_to_plot]
    unique_ids = df_cat['individual_id'].unique()[:max_individuals]

    # Color scale based on dimension progress
    norm = plt.Normalize(vmin=0, vmax=df_inds['dimension'].max())

    for ind_id in unique_ids:
        subset = df_cat[df_cat['individual_id'] == ind_id].sort_values('hop_index')
        if subset.empty: continue

        for i in range(len(subset) - 1):
            color = cm.plasma(norm(subset['dimension'].iloc[i]))
            ax.plot(subset['x'].iloc[i:i + 2], subset['y'].iloc[i:i + 2],
                    color=color, linewidth=2.5, alpha=0.9, zorder=5)

        # Mark path nodes
        ax.scatter(subset['x'], subset['y'], s=25, color='black', alpha=0.4, zorder=6)

    # --- Layer 5: Start/Target ---
    if local_meta_path:
        metadata = load_translation_metadata(local_meta_path)
        ax.scatter(metadata["LOCAL"]["start_x"], metadata["LOCAL"]["start_y"],
                   color="lime", marker="P", s=250, edgecolor="black", label="Start", zorder=10)
        ax.scatter(metadata["LOCAL"]["target_x"], metadata["LOCAL"]["target_y"],
                   color="magenta", marker="X", s=250, edgecolor="black", label="Target", zorder=10)

    # Formatting
    ax.set_title(f"FPGA Pathfinding: {category_to_plot} Population Over Search Space", fontsize=18)
    ax.set_xlabel("Local X (m)")
    ax.set_ylabel("Local Y (m)")
    ax.set_aspect("equal")
    ax.legend(loc='upper right')
    ax.grid(True, alpha=0.2)

    # Colorbar
    sm = plt.cm.ScalarMappable(cmap=cm.plasma, norm=norm)
    plt.colorbar(sm, ax=ax, label="Progress (Dimension Index)")

    plt.tight_layout()
    plt.show()
    

def visualize_fpga_paths(path_csv, dim_csv, obs_csv, max_individuals=5):
    """
    Plots trajectories from PTH_TST.CSV with dimension markers.
    """
    # 1️⃣ Load Data
    df_paths = pd.read_csv(path_csv)
    df_dims = pd.read_csv(dim_csv)
    df_obs = pd.read_csv(obs_csv)

    # 2️⃣ Load Obstacles
    geometries = []
    for _, group in df_obs.groupby("geom_id"):
        geom_type = int(group["geom_type"].iloc[0])
        coords = list(zip(group.sort_values("vertex_id")["x"], group.sort_values("vertex_id")["y"]))
        if geom_type == 0:
            geometries.append(Polygon(coords))
        elif geom_type == 1:
            geometries.append(LineString(coords))
        else:
            geometries.append(Point(coords[0]))
    gdf_obstacles = gpd.GeoDataFrame(geometry=geometries)

    # 3️⃣ Create Plot
    fig, ax = plt.subplots(figsize=(16, 9))

    # Plot Obstacles
    gdf_obstacles.plot(ax=ax, color="lightgray", edgecolor="black", alpha=0.5, zorder=1)

    # 4️⃣ Plot Dimension Boundaries (Vertical Lines)
    # Using 'min' as the vertical line position for each dimension
    for _, dim in df_dims.iterrows():
        ax.axvline(x=dim['min'], color='blue', linestyle='--', alpha=0.3, linewidth=1, zorder=2)
        # Optional: Label the dimensions
        ax.text(dim['min'], ax.get_ylim()[0], f"D{int(dim['slice_id'])}",
                rotation=90, color='blue', fontsize=8, alpha=0.5)

    # 5️⃣ Plot Individual Paths
    unique_ids = df_paths['Path_ID'].unique()[:max_individuals]
    colors = cm.plasma(np.linspace(0, 0.8, len(unique_ids)))

    for path_id, color in zip(unique_ids, colors):
        subset = df_paths[df_paths['Path_ID'] == path_id].sort_values('Hop')

        # Draw path line
        ax.plot(subset['X'], subset['Y'], color=color, linewidth=2.5, alpha=0.8,
                label=f"Path {path_id}", zorder=4)

        # Draw hops
        ax.scatter(subset['X'], subset['Y'], color=color, s=30, edgecolor='black', zorder=5)

    # Final Styling
    ax.set_title("FPGA Connectivity Test: Hops Across Adaptive Dimensions")
    ax.set_xlabel("Local X (m)")
    ax.set_ylabel("Local Y (m)")
    ax.set_aspect("equal")
    ax.legend(loc='upper right', title="Sample Paths")
    ax.grid(alpha=0.2)

    plt.tight_layout()
    plt.show()



def main():

    input_gpkg = "all_keji_obstacles.gpkg"

    reconstructed_csv_path = "from_fpga/d_18-vitis/OBS_REC.CSV"
    rotated_csv_path = "from_fpga/d_18-vitis/OBS_ROT.CSV"
    rotated_metadata_path = "from_fpga/d_18-vitis/ROT.MET"

    local_csv_path = "from_fpga/d_18-vitis/OBS_LOC.CSV"
    local_meta_path = "from_fpga/d_18-vitis/LOC.MET"
    dim_csv_path    = "from_fpga/d_18-vitis/FIN_DIM.CSV"
    row_csv_path    = "from_fpga/d_18-vitis/ROW_LOC.CSV"

    # # 1️⃣ Original Space
    # print("\n--- ORIGINAL SEARCH SPACE ---")
    # visualize_obstacles_from_csv(
    #     reconstructed_csv_path,
    #     start_p=start_global,
    #     target_p=target_global
    # )
    #
    # # 2️⃣ Rotated Space
    # print("\n--- ROTATED SEARCH SPACE ---")
    # visualize_rotated_search_space(
    #     rotated_csv_path,
    #     rotated_metadata_path
    # )
    #
    # # 3️⃣ Local Origin Space
    # print("\n--- LOCAL ORIGIN SEARCH SPACE ---")
    # visualize_local_search_space(
    #     local_csv_path,
    #     local_meta_path,
    #     dim_csv_path,
    #     row_csv_path
    # )


    print("\n--- INDIVIDUAL PATHS VISUALIZATION ---")
    visualize_individuals_paths_by_category(
        obstacles_csv_path="from_fpga/d_18-vitis/OBS_LOC.CSV",
        dim_csv_path=dim_csv_path,
        visualization_csv_path="from_fpga/visualization_data.csv",
        all_waypoints_csv_path="from_fpga/d_18-vitis/FIN_WPTS.CSV",  # Correct path
        local_meta_path="from_fpga/d_18-vitis/LOC.MET",
        max_individuals_per_category=32
    )

    print("\n--- SINGLE LAYER VISUALIZATION ---")
    visualize_single_population_layer(
        obstacles_csv_path="from_fpga/d_18-vitis/OBS_LOC.CSV",
        visualization_csv_path="from_fpga/visualization_data.csv",
        all_waypoints_csv_path="from_fpga/d_18-vitis/FIN_WPTS.CSV",
        dim_csv_path="from_fpga/d_18-vitis/FIN_DIM.CSV",
        local_meta_path="from_fpga/d_18-vitis/LOC.MET",
        category_to_plot="PARENT",  # Or "TRIAL"
        max_individuals=16
    )

if __name__ == "__main__":
    main()