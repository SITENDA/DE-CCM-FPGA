import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import re
import geopandas as gpd
from shapely.geometry import Polygon, LineString, Point

# ==============================
# CONFIG
# ==============================
CSV_FILE = "from_fpga/de_cheb_chaos_uav_plan_multi-vitis_2_pop_128/RESULTS_POP_128.CSV"
OBS_FILE = "from_fpga/de_cheb_chaos_uav_plan_multi-vitis_2_pop_128/OBS_LOC.CSV"
WAYPOINT_FILE = "from_fpga/de_cheb_chaos_uav_plan_multi-vitis_2_pop_128/FIN_WPTS.CSV"
META_FILE = "from_fpga/de_cheb_chaos_uav_plan_multi-vitis_2_pop_128/LOC.MET"

X_MAX = 3000
Y_MAX = 1500

DIM_FILE = "from_fpga/de_cheb_chaos_uav_plan_multi-vitis_2_pop_128/FIN_DIM.CSV"

df_dims = pd.read_csv(DIM_FILE)

# Detect correct column name automatically
dim_col = "min_x" if "min_x" in df_dims.columns else "min"
dim_bounds = df_dims[dim_col].values

# ==============================
# PARSE PATHS
# ==============================
def parse_path(path_str):
    points = re.findall(r'\(([^)]+)\)', path_str)
    return [(float(x), float(y)) for x, y in (p.split(":") for p in points)]

generations, distances, paths = [], [], []

with open(CSV_FILE, "r") as f:
    next(f)
    for line in f:
        parts = line.strip().split(",", 2)
        generations.append(int(parts[0]))
        distances.append(float(parts[2]))
        paths.append(parse_path(parts[1]))

# ==============================
# LOAD OBSTACLES
# ==============================
df_obs = pd.read_csv(OBS_FILE)

geometries = []
for _, group in df_obs.groupby("geom_id"):
    geom_type = int(group["geom_type"].iloc[0])
    coords = list(zip(group.sort_values("vertex_id")["x"],
                      group.sort_values("vertex_id")["y"]))

    if geom_type == 0:
        geometries.append(Polygon(coords))
    elif geom_type == 1:
        geometries.append(LineString(coords))
    else:
        geometries.append(Point(coords[0]))

gdf_obstacles = gpd.GeoDataFrame(geometry=geometries)

# ==============================
# LOAD START / TARGET
# ==============================
def load_metadata(path):
    meta = {}
    with open(path) as f:
        for line in f:
            if "=" in line:
                k, v = line.strip().split("=")
                meta[k.strip()] = float(v)
    return meta

meta = load_metadata(META_FILE)

start = (meta["start_x"], meta["start_y"])
target = (meta["target_x"], meta["target_y"])

# ==============================
# FITNESS PLOT
# ==============================
plt.figure()
plt.plot(generations, distances, marker='o')
plt.title("Fitness Convergence")
plt.xlabel("Generation")
plt.ylabel("Distance")
plt.grid()
plt.show()

# ==============================
# ANIMATION (FIXED)
# ==============================
fig, ax = plt.subplots(figsize=(14, 7))

# --- Static layers drawn ONCE ---
ax.set_xlim(0, X_MAX)
ax.set_ylim(0, Y_MAX)

gdf_obstacles.plot(ax=ax, color="lightgray",
                   edgecolor="black", alpha=0.4)

# --- Dimension boundaries ---
for x_val in dim_bounds:
    ax.axvline(x=x_val, color="teal",
               linestyle="--", linewidth=1,
               alpha=0.3, zorder=2)

ax.scatter(*start, color="lime", s=150, label="Start", zorder=5)
ax.scatter(*target, color="magenta", s=150, label="Target", zorder=5)

ax.set_title("Evolution of Best Path")
ax.set_xlabel("X")
ax.set_ylabel("Y")
ax.grid(alpha=0.3)
ax.legend()

# --- Dynamic objects ---
line, = ax.plot([], [], lw=3, color='red', zorder=10)
start_line, = ax.plot([], [], lw=2, color='lime', linestyle='--', zorder=9)
end_line, = ax.plot([], [], lw=2, color='magenta', linestyle='--', zorder=9)   # 🔥 stronger line

points, = ax.plot([], [], 'bo', markersize=4, zorder=11)

def init():
    line.set_data([], [])
    points.set_data([], [])
    return line, points

def update(frame):
    path = paths[frame]

    xs = [p[0] for p in path]
    ys = [p[1] for p in path]

    if len(xs) > 0:
        # main path
        line.set_data(xs, ys)

        # start edge
        start_line.set_data([start[0], xs[0]],
                            [start[1], ys[0]])

        # end edge
        end_line.set_data([xs[-1], target[0]],
                          [ys[-1], target[1]])
    else:
        line.set_data([], [])
        start_line.set_data([], [])
        end_line.set_data([], [])

    points.set_data(xs, ys)

    ax.set_title(f"Gen {generations[frame]} | Dist={distances[frame]:.2f}")

    return line, points, start_line, end_line

ani = animation.FuncAnimation(
    fig,
    update,
    frames=len(paths),
    init_func=init,
    interval=100,
    blit=False   # 🔥 IMPORTANT for proper redraw
)

plt.show()