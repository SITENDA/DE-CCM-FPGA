import pandas as pd
import geopandas as gpd
import matplotlib.pyplot as plt
from shapely.geometry import Polygon, LineString, Point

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
    scatter = ax.scatter(
        df_wpts["x"],
        df_wpts["y"],
        c=df_wpts["dimension_id"],
        cmap="viridis",
        s=30,
        edgecolor="black",
        linewidth=0.3,
        zorder=5
    )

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


def main():

    reconstructed_csv_path = "from_fpga/de_cheb_chaos_uav_d_34-vitis/OBS_REC.CSV"
    rotated_csv_path = "from_fpga/de_cheb_chaos_uav_d_34-vitis/OBS_ROT.CSV"
    rotated_metadata_path = "from_fpga/de_cheb_chaos_uav_d_34-vitis/ROT.MET"

    local_csv_path = "from_fpga/de_cheb_chaos_uav_d_34-vitis/OBS_LOC.CSV"
    local_meta_path = "from_fpga/de_cheb_chaos_uav_d_34-vitis/LOC.MET"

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
        dim_csv_path="from_fpga/de_cheb_chaos_uav_d_34-vitis/DIM_LOC.CSV",
        row_csv_path="from_fpga/de_cheb_chaos_uav_d_34-vitis/ROW_LOC.CSV"
    )

    print("\n--- FINAL WAYPOINTS ---")

    visualize_final_waypoints(
        local_csv_path="from_fpga/de_cheb_chaos_uav_d_34-vitis/OBS_LOC.CSV",
        waypoints_csv_path="from_fpga/de_cheb_chaos_uav_d_34-vitis/FIN_WPTS.CSV",
        local_meta_path="from_fpga/de_cheb_chaos_uav_d_34-vitis/LOC.MET",
        dim_csv_path="from_fpga/de_cheb_chaos_uav_d_34-vitis/DIM_LOC.CSV",
        row_csv_path="from_fpga/de_cheb_chaos_uav_d_34-vitis/ROW_LOC.CSV"
    )


if __name__ == "__main__":
    main()