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

# def visualize_local_search_space(local_csv_path,
#                                   local_meta_path,
#                                   dim_csv_path=None,
#                                   row_csv_path=None,
#                                   buffer_distance=2.0,
#                                   show_forbidden=True):
#     """
#     Visualize translated (local origin) mission space
#     including dimension and row slices.
#     """
#
#     metadata = load_translation_metadata(local_meta_path)
#
#     local_start = (
#         metadata["LOCAL"]["start_x"],
#         metadata["LOCAL"]["start_y"]
#     )
#
#     local_target = (
#         metadata["LOCAL"]["target_x"],
#         metadata["LOCAL"]["target_y"]
#     )
#
#     print("Local Start:", local_start)
#     print("Local Target:", local_target)
#
#     # ---------------------------------------------------------
#     # Base obstacle plot
#     # ---------------------------------------------------------
#     gdf = visualize_obstacles_from_csv(
#         local_csv_path,
#         start_p=local_start,
#         target_p=local_target,
#         buffer_distance=buffer_distance,
#         show_forbidden=show_forbidden
#     )
#
#     ax = plt.gca()
#
#     # Initialize safely
#     df_dims = None
#     df_rows = None
#
#     # ---------------------------------------------------------
#     # Plot Vertical Dimension Lines
#     # ---------------------------------------------------------
#     if dim_csv_path is not None:
#         df_dims = load_axis_slices(dim_csv_path)
#
#         for _, row in df_dims.iterrows():
#             ax.axvline(x=row["min"],
#                        color="teal",
#                        linestyle="--",
#                        linewidth=1,
#                        alpha=0.5)
#
#         # Draw last boundary
#         ax.axvline(x=df_dims["max"].iloc[-1],
#                    color="teal",
#                    linestyle="--",
#                    linewidth=1,
#                    alpha=0.5)
#
#     # ---------------------------------------------------------
#     # Plot Horizontal Row Lines
#     # ---------------------------------------------------------
#     if row_csv_path is not None:
#         df_rows = load_axis_slices(row_csv_path)
#
#         for _, row in df_rows.iterrows():
#             ax.axhline(y=row["min"],
#                        color="purple",
#                        linestyle="--",
#                        linewidth=1,
#                        alpha=0.5)
#
#         # Draw top boundary
#         ax.axhline(y=df_rows["max"].iloc[0],
#                    color="purple",
#                    linestyle="--",
#                    linewidth=1,
#                    alpha=0.5)
#
#     # ---------------------------------------------------------
#     # Title
#     # ---------------------------------------------------------
#     num_dims = len(df_dims) if df_dims is not None else 0
#     num_rows = len(df_rows) if df_rows is not None else 0
#
#     ax.set_title(
#         f"LOCAL ORIGIN SEARCH SPACE\n"
#         f"Geometries: {len(gdf)} | "
#         f"Dimensions: {num_dims} | "
#         f"Rows: {num_rows}"
#     )
#
#     ax.set_aspect("equal")
#     plt.tight_layout()
#     plt.show()
#
#     return gdf
#


import pandas as pd
import geopandas as gpd
import matplotlib.pyplot as plt
from shapely.geometry import Polygon, LineString, Point


def visualize_local_search_space(local_csv_path,
                                local_meta_path,
                                dim_csv_path=None,
                                row_csv_path=None,
                                buffer_distance=2.0,
                                show_forbidden=True):
    """
    Visualize local search space:
    - Obstacles (clearly visible)
    - Dimension slices (vertical)
    - Row slices (horizontal)
    - Start & Target
    """

    # ---------------------------------------------------------
    # Load metadata (start/target)
    # ---------------------------------------------------------
    metadata = load_translation_metadata(local_meta_path)

    local_start = (metadata["LOCAL"]["start_x"], metadata["LOCAL"]["start_y"])
    local_target = (metadata["LOCAL"]["target_x"], metadata["LOCAL"]["target_y"])

    # ---------------------------------------------------------
    # Load obstacles from CSV (EXPLICIT now 🔥)
    # ---------------------------------------------------------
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

    gdf = gpd.GeoDataFrame(geometry=geometries)

    # ---------------------------------------------------------
    # Plot setup
    # ---------------------------------------------------------
    fig, ax = plt.subplots(figsize=(14, 10))

    # ---------------------------------------------------------
    # 🔵 Obstacles (clean + visible)
    # ---------------------------------------------------------
    gdf.plot(
        ax=ax,
        facecolor="#9e9e9e",   # neutral gray
        edgecolor="black",
        linewidth=0.6,
        alpha=0.85,
        zorder=2
    )

    # ---------------------------------------------------------
    # 🔴 Forbidden zones (optional)
    # ---------------------------------------------------------
    if show_forbidden:
        forbidden = gdf.geometry.buffer(buffer_distance).union_all()
        gpd.GeoSeries([forbidden]).boundary.plot(
            ax=ax,
            color="red",
            linewidth=1,
            linestyle=":",
            alpha=0.5,
            zorder=3
        )

    # ---------------------------------------------------------
    # 🟢 Start & Target
    # ---------------------------------------------------------
    ax.scatter(*local_start, color="lime", marker="P",
               s=200, edgecolor="black", zorder=5, label="Start")

    ax.scatter(*local_target, color="magenta", marker="X",
               s=200, edgecolor="black", zorder=5, label="Target")

    # ---------------------------------------------------------
    # 🔵 Dimension lines (vertical slices)
    # ---------------------------------------------------------
    df_dims = None
    if dim_csv_path is not None:
        df_dims = load_axis_slices(dim_csv_path)

        for _, row in df_dims.iterrows():
            ax.axvline(
                x=row["min"],
                color="teal",
                linestyle="--",
                linewidth=1,
                alpha=0.5,
                zorder=1
            )

        ax.axvline(
            x=df_dims["max"].iloc[-1],
            color="teal",
            linestyle="--",
            linewidth=1,
            alpha=0.5,
            zorder=1
        )

    # ---------------------------------------------------------
    # 🟣 Row lines (horizontal slices)
    # ---------------------------------------------------------
    df_rows = None
    if row_csv_path is not None:
        df_rows = load_axis_slices(row_csv_path)

        for _, row in df_rows.iterrows():
            ax.axhline(
                y=row["min"],
                color="purple",
                linestyle="--",
                linewidth=1,
                alpha=0.5,
                zorder=1
            )

        ax.axhline(
            y=df_rows["max"].iloc[0],
            color="purple",
            linestyle="--",
            linewidth=1,
            alpha=0.5,
            zorder=1
        )

    # ---------------------------------------------------------
    # Title
    # ---------------------------------------------------------
    num_dims = len(df_dims) if df_dims is not None else 0
    num_rows = len(df_rows) if df_rows is not None else 0

    ax.set_title(
        f"LOCAL ORIGIN SEARCH SPACE\n"
        f"Obstacles: {len(gdf)} | Dimensions: {num_dims} | Rows: {num_rows}",
        fontsize=14,
        fontweight="bold"
    )

    ax.set_xlabel("Local X (meters)")
    ax.set_ylabel("Local Y (meters)")
    ax.set_aspect("equal")

    ax.grid(True, linestyle='--', alpha=0.3)

    ax.legend()

    plt.tight_layout()
    plt.show()

    return gdf


import pandas as pd
import geopandas as gpd
import matplotlib.pyplot as plt
from shapely.geometry import Polygon, LineString, Point


def visualize_local_search_with_waypoints(local_csv_path,
                                          local_meta_path,
                                          waypoints_csv_path,
                                          dim_csv_path=None,
                                          row_csv_path=None,
                                          buffer_distance=2.0,
                                          show_forbidden=True):
    """
    Visualize:
    - Local search space (obstacles)
    - Dimension & row slices
    - Start & Target
    - 🔥 Waypoints (FIN_WPTS.CSV) clearly visible
    """

    # ---------------------------------------------------------
    # Load metadata
    # ---------------------------------------------------------
    metadata = load_translation_metadata(local_meta_path)

    local_start = (metadata["LOCAL"]["start_x"], metadata["LOCAL"]["start_y"])
    local_target = (metadata["LOCAL"]["target_x"], metadata["LOCAL"]["target_y"])

    # ---------------------------------------------------------
    # Load obstacles
    # ---------------------------------------------------------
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

    gdf = gpd.GeoDataFrame(geometry=geometries)

    # ---------------------------------------------------------
    # Load waypoints (🔥 key addition)
    # ---------------------------------------------------------
    df_wpts = pd.read_csv(waypoints_csv_path)

    # ---------------------------------------------------------
    # Plot
    # ---------------------------------------------------------
    fig, ax = plt.subplots(figsize=(14, 10))

    # ------------------------------
    # Obstacles
    # ------------------------------
    gdf.plot(
        ax=ax,
        facecolor="#9e9e9e",
        edgecolor="black",
        linewidth=0.6,
        alpha=0.85,
        zorder=2
    )

    # ------------------------------
    # Forbidden zones
    # ------------------------------
    if show_forbidden:
        forbidden = gdf.geometry.buffer(buffer_distance).union_all()
        gpd.GeoSeries([forbidden]).boundary.plot(
            ax=ax,
            color="red",
            linewidth=1,
            linestyle=":",
            alpha=0.5,
            zorder=3
        )

    # ------------------------------
    # 🔥 Waypoints (CLEAR + VISIBLE)
    # ------------------------------
    scatter = ax.scatter(
        df_wpts["x"],
        df_wpts["y"],
        c=df_wpts["dimension_id"],      # color by dimension
        cmap="viridis",
        s=50,
        edgecolor="black",
        linewidth=0.5,
        zorder=6,
        label="Waypoints"
    )

    plt.colorbar(scatter, ax=ax, label="Dimension ID")

    # ------------------------------
    # Start / Target
    # ------------------------------
    ax.scatter(*local_start, color="lime", marker="P",
               s=220, edgecolor="black", zorder=7, label="Start")

    ax.scatter(*local_target, color="magenta", marker="X",
               s=220, edgecolor="black", zorder=7, label="Target")

    # ------------------------------
    # Dimension lines
    # ------------------------------
    df_dims = None
    if dim_csv_path is not None:
        df_dims = load_axis_slices(dim_csv_path)

        for _, row in df_dims.iterrows():
            ax.axvline(row["min"], color="teal",
                       linestyle="--", linewidth=1, alpha=0.4, zorder=1)

        ax.axvline(df_dims["max"].iloc[-1],
                   color="teal", linestyle="--",
                   linewidth=1, alpha=0.4, zorder=1)

    # ------------------------------
    # Row lines
    # ------------------------------
    df_rows = None
    if row_csv_path is not None:
        df_rows = load_axis_slices(row_csv_path)

        for _, row in df_rows.iterrows():
            ax.axhline(row["min"], color="purple",
                       linestyle="--", linewidth=1, alpha=0.4, zorder=1)

        ax.axhline(df_rows["max"].iloc[0],
                   color="purple", linestyle="--",
                   linewidth=1, alpha=0.4, zorder=1)

    # ---------------------------------------------------------
    # Title
    # ---------------------------------------------------------
    ax.set_title(
        f"LOCAL SEARCH SPACE WITH WAYPOINTS\n"
        f"Obstacles: {len(gdf)} | Waypoints: {len(df_wpts)}",
        fontsize=14,
        fontweight="bold"
    )

    ax.set_xlabel("Local X (meters)")
    ax.set_ylabel("Local Y (meters)")
    ax.set_aspect("equal")

    ax.grid(True, linestyle='--', alpha=0.3)

    ax.legend()

    plt.tight_layout()
    plt.show()

    return df_wpts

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


def visualize_corner_waypoints(local_csv_path,
                               corner_csv_path,
                               local_meta_path=None,
                               dim_csv_path=None,  # Added parameter
                               offset_dist=5.0):
    """
    Plots:
        - Local Obstacles (gray polygons)
        - Corner Waypoints (colored by geometry)
        - Bisector lines (visualizing the 5m shift)
        - Adaptive Dimensions (vertical teal dashed lines)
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

    # 2️⃣ Load Corner Waypoints
    df_corners = pd.read_csv(corner_csv_path)

    # 3️⃣ Create Figure
    fig, ax = plt.subplots(figsize=(18, 10))

    # 4️⃣ Optional: Plot Adaptive Dimensions
    if dim_csv_path is not None:
        # Re-using your slice loading pattern
        df_dims = pd.read_csv(dim_csv_path)

        # Plot each slice start line
        for _, row in df_dims.iterrows():
            ax.axvline(x=row["min"],
                       color="teal",
                       linestyle="--",
                       linewidth=0.8,
                       alpha=0.5,
                       zorder=1)

        # Plot the final boundary line
        if not df_dims.empty:
            ax.axvline(x=df_dims["max"].iloc[-1],
                       color="teal",
                       linestyle="--",
                       linewidth=0.8,
                       alpha=0.5,
                       zorder=1)

    # 5️⃣ Plot Obstacles
    gdf_obstacles.plot(ax=ax, color="lightgray", edgecolor="black", alpha=0.6, zorder=2)

    # 6️⃣ Plot Original Vertices
    ax.scatter(df_obs["x"], df_obs["y"], color="black", s=5, alpha=0.3, zorder=3)

    # 7️⃣ Plot Corner Waypoints
    scatter = ax.scatter(
        df_corners["x"],
        df_corners["y"],
        c=df_corners["parent_geom_id"],
        cmap="tab20",
        s=40,
        edgecolor="white",
        linewidth=0.5,
        zorder=5,
        label="Corner Waypoints"
    )

    # 8️⃣ Draw Bisector Lines
    df_merge = pd.merge(
        df_corners,
        df_obs,
        left_on=["vertex_id", "parent_geom_id"],
        right_on=["vertex_id", "geom_id"],
        suffixes=('_corner', '_orig')
    )

    for _, row in df_merge.iterrows():
        ax.plot(
            [row['x_orig'], row['x_corner']],
            [row['y_orig'], row['y_corner']],
            color="red", linestyle=":", linewidth=0.6, alpha=0.5, zorder=4
        )

    # 9️⃣ Plot Start/Target
    if local_meta_path is not None:
        metadata = load_translation_metadata(local_meta_path)
        ax.scatter(metadata["LOCAL"]["start_x"], metadata["LOCAL"]["start_y"],
                   color="lime", marker="P", s=250, edgecolor="black", label="Start", zorder=6)
        ax.scatter(metadata["LOCAL"]["target_x"], metadata["LOCAL"]["target_y"],
                   color="magenta", marker="X", s=250, edgecolor="black", label="Target", zorder=6)

    # Final Styling
    ax.set_title(
        f"ADAPTIVE DIMENSIONS & CORNER WAYPOINTS\nWaypoints: {len(df_corners)} | Slices: {len(df_dims) if dim_csv_path else 'N/A'}")
    ax.set_aspect("equal")
    ax.set_xlabel("Local X (meters)")
    ax.set_ylabel("Local Y (meters)")

    plt.tight_layout()
    plt.show()


def visualize_individuals_paths(local_csv_path,
                                pop_init_csv_path,  # 👈 Path to your new POP_INIT.CSV
                                all_waypoints_csv_path,  # 👈 Actual waypoints from PS
                                local_meta_path,
                                max_individuals=5):
    # 1️⃣ Load Individuals Data from the new POP_INIT format
    # format: individual_id,hop_id,dim_id,local_id,is_terminal,fwd_mask_hex,fwd_mask_bin
    df_inds = pd.read_csv(pop_init_csv_path)

    # 2️⃣ Load Actual Waypoint Coordinates
    df_waypoint_coords = pd.read_csv(all_waypoints_csv_path)

    # Create a lookup key based on your CSV structure (dim_id and local_id)
    df_waypoint_coords['lookup'] = (df_waypoint_coords['dimension_id'].astype(str) + "_" +
                                    df_waypoint_coords['local_id'].astype(str))
    waypoint_map = df_waypoint_coords.set_index('lookup')[['x', 'y']].to_dict('index')

    # 3️⃣ Clean and Map Data
    # Filter out invalid dimensions if necessary (e.g., 255)
    df_inds = df_inds[df_inds['dim_id'] < 255].copy()

    # Create the same lookup key for the population data
    df_inds['lookup'] = (df_inds['dim_id'].astype(str) + "_" +
                         df_inds['local_id'].astype(str))

    # 4️⃣ Apply Mapping to get exact X,Y coordinates
    df_inds['x'] = df_inds['lookup'].map(lambda x: waypoint_map.get(x, {'x': np.nan})['x'])
    df_inds['y'] = df_inds['lookup'].map(lambda x: waypoint_map.get(x, {'y': np.nan})['y'])

    # Drop rows that didn't find a coordinate match
    df_inds = df_inds.dropna(subset=['x', 'y'])

    # 5️⃣ Load Obstacles
    df_obs = pd.read_csv(local_csv_path)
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

    # 6️⃣ Create Plot
    fig, ax = plt.subplots(figsize=(15, 10))
    gdf_obstacles.plot(ax=ax, color="lightgray", edgecolor="black", alpha=0.5, zorder=1)

    # 7️⃣ Plot Individual Paths
    unique_ids = df_inds['individual_id'].unique()[:max_individuals]
    colors = cm.jet(np.linspace(0, 1, len(unique_ids)))

    for ind_id, color in zip(unique_ids, colors):
        # Sort by hop_id to ensure the line connects points in order
        subset = df_inds[df_inds['individual_id'] == ind_id].sort_values('hop_id')

        if subset.empty:
            continue

        # Draw path line
        ax.plot(subset['x'], subset['y'], color=color, linewidth=2, alpha=0.8,
                label=f"Ind {ind_id}", zorder=4)

        # Highlight the terminal point (the end of the path)
        terminal_pt = subset[subset['is_terminal'] == 1]
        if not terminal_pt.empty:
            ax.scatter(terminal_pt['x'], terminal_pt['y'], color=color,
                       marker='o', s=80, edgecolors='white', linewidths=1.5, zorder=6)

        # Standard hop markers
        ax.scatter(subset['x'], subset['y'], color=color, s=20, alpha=0.6, zorder=5)

    # 8️⃣ Plot Start/Target from Metadata
    if local_meta_path is not None:
        metadata = load_translation_metadata(local_meta_path)
        ax.scatter(metadata["LOCAL"]["start_x"], metadata["LOCAL"]["start_y"],
                   color="lime", marker="P", s=250, edgecolor="black", label="Start", zorder=10)
        ax.scatter(metadata["LOCAL"]["target_x"], metadata["LOCAL"]["target_y"],
                   color="magenta", marker="X", s=250, edgecolor="black", label="Target", zorder=10)

    # Final Styling
    ax.set_title(f"FPGA Path Visualization: Initial Population (First {len(unique_ids)} Individuals)")
    ax.set_xlabel("Local X (m)")
    ax.set_ylabel("Local Y (m)")
    ax.set_aspect("equal")
    ax.legend(loc='center left', bbox_to_anchor=(1, 0.5), title="Population")

    plt.tight_layout()
    plt.show()


def visualize_individuals_paths_prev(local_csv_path,
                                visualization_csv_path,
                                all_waypoints_csv_path,  # 👈 Load actual waypoints
                                local_meta_path,         # 👈 Add this missing argument
                                max_individuals=5):
    # 1️⃣ Load Individuals Data (from debug stream)
    df_inds = pd.read_csv(visualization_csv_path)

    # 2️⃣ Load Actual Waypoint Coordinates
    # This CSV must contain the [x, y] generated in the PS for every (dim, loc) pair
    df_waypoint_coords = pd.read_csv(all_waypoints_csv_path)

    # Create a lookup key (e.g., "dim_id_loc_id")
    df_waypoint_coords['lookup'] = df_waypoint_coords['dimension_id'].astype(str) + "_" + df_waypoint_coords[
        'local_id'].astype(str)
    waypoint_map = df_waypoint_coords.set_index('lookup')[['x', 'y']].to_dict('index')

    # 3️⃣ Clean and Map Data
    df_inds = df_inds[df_inds['dimension'] < 255].copy()
    df_inds['lookup'] = df_inds['dimension'].astype(str) + "_" + df_inds['location'].astype(str)

    # 4️⃣ Apply Mapping to get exact X,Y
    df_inds['x'] = df_inds['lookup'].map(lambda x: waypoint_map.get(x, {'x': np.nan})['x'])
    df_inds['y'] = df_inds['lookup'].map(lambda x: waypoint_map.get(x, {'y': np.nan})['y'])

    # 5️⃣ Load Obstacles
    df_obs = pd.read_csv(local_csv_path)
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

    # 6️⃣ Create Plot
    fig, ax = plt.subplots(figsize=(15, 10))

    # Plot Obstacles
    gdf_obstacles.plot(ax=ax, color="lightgray", edgecolor="black", alpha=0.5, zorder=1)

    # 7️⃣ Plot Individual Paths
    unique_ids = df_inds['individual_id'].unique()[:max_individuals]
    # Using a high-contrast colormap for individual paths
    colors = cm.jet(np.linspace(0, 1, len(unique_ids)))

    for ind_id, color in zip(unique_ids, colors):
        subset = df_inds[df_inds['individual_id'] == ind_id].sort_values('hop_index')

        if subset.empty:
            continue

        fitness = subset['fitness'].iloc[0]

        # Draw path line (zorder 4 ensures it's above obstacles but below markers)
        ax.plot(subset['x'], subset['y'], color=color, linewidth=2, alpha=0.9,
                label=f"Ind {ind_id} (Fit: {fitness:.1f})", zorder=4)

        # Draw arrows or markers at each hop to show direction
        ax.scatter(subset['x'], subset['y'], color=color, s=15, alpha=0.5, zorder=5)

    # 8️⃣ Plot Start/Target from Metadata
    if local_meta_path is not None:
        # Assuming load_translation_metadata is defined in your script
        metadata = load_translation_metadata(local_meta_path)
        ax.scatter(metadata["LOCAL"]["start_x"], metadata["LOCAL"]["start_y"],
                   color="lime", marker="P", s=250, edgecolor="black", label="Start", zorder=10)
        ax.scatter(metadata["LOCAL"]["target_x"], metadata["LOCAL"]["target_y"],
                   color="magenta", marker="X", s=250, edgecolor="black", label="Target", zorder=10)

    # Final Styling
    ax.set_title(f"FPGA GA Population: Path Analysis (First {len(unique_ids)} Individuals)")
    ax.set_xlabel("Local X (m)")
    ax.set_ylabel("Local Y (m)")
    ax.set_aspect("equal")

    # Place legend outside to keep the map clear
    ax.legend(loc='center left', bbox_to_anchor=(1, 0.5), title="Population Info")

    plt.tight_layout()
    plt.show()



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

    # --------------------------------------------------
    # 1️⃣ Load Individuals
    # --------------------------------------------------
    df_inds = pd.read_csv(visualization_csv_path)

    # --------------------------------------------------
    # 2️⃣ Load Waypoints and CREATE LOOKUP
    # --------------------------------------------------
    df_waypoints = pd.read_csv(all_waypoints_csv_path)

    df_waypoints['lookup'] = (
        df_waypoints['dimension_id'].astype(str) + "_" +
        df_waypoints['local_id'].astype(str)
    )

    waypoint_map = df_waypoints.set_index('lookup')[['x', 'y']].to_dict('index')

    # --------------------------------------------------
    # 2️⃣.1 MAP (dimension, location) → (x, y)
    # --------------------------------------------------
    df_inds['lookup'] = (
        df_inds['dimension'].astype(str) + "_" +
        df_inds['location'].astype(str)
    )

    df_inds['x'] = df_inds['lookup'].map(
        lambda k: waypoint_map.get(k, {}).get('x', np.nan)
    )
    df_inds['y'] = df_inds['lookup'].map(
        lambda k: waypoint_map.get(k, {}).get('y', np.nan)
    )

    # Remove invalid rows safely
    df_inds = df_inds.dropna(subset=['x', 'y'])

    # --------------------------------------------------
    # 3️⃣ Load Obstacles
    # --------------------------------------------------
    df_obs = pd.read_csv(obstacles_csv_path)

    geometries = []
    for _, group in df_obs.groupby("geom_id"):
        geom_type = int(group["geom_type"].iloc[0])
        coords = list(zip(
            group.sort_values("vertex_id")["x"],
            group.sort_values("vertex_id")["y"]
        ))

        if geom_type == 0:
            geometries.append(Polygon(coords))
        elif geom_type == 1:
            geometries.append(LineString(coords))
        else:
            geometries.append(Point(coords[0]))

    gdf_obstacles = gpd.GeoDataFrame(geometry=geometries)

    # --------------------------------------------------
    # 4️⃣ Setup Plot
    # --------------------------------------------------
    fig, ax = plt.subplots(figsize=(16, 10))

    gdf_obstacles.plot(
        ax=ax,
        color="lightgray",
        edgecolor="black",
        alpha=0.5,
        zorder=1
    )

    # --------------------------------------------------
    # 4️⃣.1 Plot Dimension Lines
    # --------------------------------------------------
    if dim_csv_path is not None:
        df_dims = pd.read_csv(dim_csv_path)

        for _, row in df_dims.iterrows():
            ax.axvline(
                x=row["min"],
                color="teal",
                linestyle="--",
                linewidth=1,
                alpha=0.5,
                zorder=2
            )

        # final boundary
        ax.axvline(
            x=df_dims["max"].iloc[-1],
            color="teal",
            linestyle="--",
            linewidth=1,
            alpha=0.5,
            zorder=2
        )

    # --------------------------------------------------
    # 5️⃣ Plot by CATEGORY
    # --------------------------------------------------
    categories = df_inds['category'].unique()

    category_colors = {
        "PARENT": cm.Blues,
        "MUTANT": cm.Oranges,
        "TRIAL": cm.Greens
    }

    for category in categories:

        df_cat = df_inds[df_inds['category'] == category]

        unique_ids = df_cat['individual_id'].unique()[:max_individuals_per_category]

        colors = category_colors.get(category, cm.jet)(
            np.linspace(0.3, 1, len(unique_ids))
        )

        for ind_id, color in zip(unique_ids, colors):

            subset = df_cat[df_cat['individual_id'] == ind_id] \
                        .sort_values('hop_index')

            if subset.empty:
                continue

            # --- Path gradient ---
            norm_dims = subset['dimension'] / subset['dimension'].max()
            colors_dim = cm.viridis(norm_dims)  # This returns a NumPy ndarray

            for i in range(len(subset) - 1):
                ax.plot(
                    subset['x'].iloc[i:i + 2],
                    subset['y'].iloc[i:i + 2],
                    color=colors_dim[i],  # <--- CHANGE THIS: .iloc[i] to [i]
                    linewidth=2,
                    zorder=4
                )

            # --- Points ---
            ax.scatter(
                subset['x'],
                subset['y'],
                color=color,
                s=20,
                alpha=0.7,
                zorder=5
            )

    # --------------------------------------------------
    # 6️⃣ Start / Target
    # --------------------------------------------------
    if local_meta_path is not None:
        metadata = load_translation_metadata(local_meta_path)

        ax.scatter(
            metadata["LOCAL"]["start_x"],
            metadata["LOCAL"]["start_y"],
            color="lime",
            marker="P",
            s=250,
            edgecolor="black",
            label="Start",
            zorder=10
        )

        ax.scatter(
            metadata["LOCAL"]["target_x"],
            metadata["LOCAL"]["target_y"],
            color="magenta",
            marker="X",
            s=250,
            edgecolor="black",
            label="Target",
            zorder=10
        )

    # --------------------------------------------------
    # 7️⃣ Styling
    # --------------------------------------------------
    ax.set_title("FPGA DE Population: Paths by Category")
    ax.set_xlabel("X (m)")
    ax.set_ylabel("Y (m)")
    ax.set_aspect("equal")

    ax.legend(loc='center left', bbox_to_anchor=(1, 0.5))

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


def main():

    input_gpkg = "all_keji_obstacles.gpkg"

    reconstructed_csv_path = "from_fpga/d_15-vitis/OBS_REC.CSV"
    rotated_csv_path = "from_fpga/d_15-vitis/OBS_ROT.CSV"
    rotated_metadata_path = "from_fpga/d_15-vitis/ROT.MET"

    local_csv_path = "from_fpga/d_15-vitis/OBS_LOC.CSV"
    local_meta_path = "from_fpga/d_15-vitis/LOC.MET"
    corner_csv_path = "from_fpga/d_15-vitis/CNR_LOC.CSV"
    dim_csv_path    = "from_fpga/d_15-vitis/DIM_LOC.CSV"
    row_csv_path    = "from_fpga/d_15-vitis/ROW_LOC.CSV"
    all_waypoints_csv_path = "from_fpga/d_15-vitis/FIN_WPTS.CSV"

    # 1️⃣ Original Space
    print("\n--- ORIGINAL SEARCH SPACE ---")
    visualize_obstacles_from_csv(
        reconstructed_csv_path,
        start_p=start_global,
        target_p=target_global
    )

    # 2️⃣ Rotated Space
    print("\n--- ROTATED SEARCH SPACE ---")
    visualize_rotated_search_space(
        rotated_csv_path,
        rotated_metadata_path
    )

    # 3️⃣ Local Origin Space
    print("\n--- LOCAL ORIGIN SEARCH SPACE ---")
    visualize_local_search_space(
        local_csv_path,
        local_meta_path,
        dim_csv_path,
        row_csv_path
    )

    visualize_local_search_with_waypoints(
        local_csv_path,
        local_meta_path,
        all_waypoints_csv_path,
        dim_csv_path,
        row_csv_path
    )

    print("\n--- CORNER WAYPOINTS VISUALIZATION ---")
    visualize_corner_waypoints(
        local_csv_path,
        corner_csv_path,
        local_meta_path,
        dim_csv_path
    )

    # print("\n--- INDIVIDUAL PATHS VISUALIZATION ---")
    # visualize_individuals_paths(
    #     local_csv_path="from_fpga/d_15-vitis/OBS_LOC.CSV",
    #     pop_init_csv_path="from_fpga/d_15-vitis/POP_INIT.CSV",  # 👈 Updated to your new DDR-exported CSV
    #     all_waypoints_csv_path=all_waypoints_csv_path,
    #     local_meta_path="from_fpga/d_15-vitis/LOC.MET",
    #     max_individuals=10
    # )


    # --- Execution ---
    # base_path = "from_fpga/d_15-vitis/"
    # visualize_fpga_paths(
    #     path_csv=f"{base_path}PTH_TST.CSV",
    #     dim_csv=f"{base_path}DIM_LOC.CSV",
    #     obs_csv=f"{base_path}OBS_LOC.CSV",
    #     max_individuals=5
    # )

    print("\n--- INDIVIDUAL PATHS VISUALIZATION ---")
    visualize_individuals_paths_by_category(
        obstacles_csv_path="from_fpga/d_15-vitis/OBS_LOC.CSV",
        dim_csv_path="from_fpga/d_15-vitis/DIM_LOC.CSV",
        visualization_csv_path="from_fpga/visualization_data.csv",
        all_waypoints_csv_path=all_waypoints_csv_path,  # Correct path
        local_meta_path="from_fpga/d_15-vitis/LOC.MET",
        max_individuals_per_category=10
    )

    # visualize_waypoints_with_original_gpkg(
    #     input_gpkg,
    #     "from_fpga/waypoints_info.csv",
    #     "from_fpga/d_15-vitis/ROT.MET",
    #     "from_fpga/d_15-vitis/LOC.MET",
    #     dim_csv_path="from_fpga/d_15-vitis/DIM_LOC.CSV"
    # )


if __name__ == "__main__":
    main()