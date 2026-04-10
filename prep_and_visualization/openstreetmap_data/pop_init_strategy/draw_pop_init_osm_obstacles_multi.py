##  /home/amos/sw_comparables/openstreetmap/osm_v1/pop_init_strategy/draw_pop_init_osm_obstacles_multi.py

import numpy as np
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, Circle
from pathlib import Path
import csv

# =================================================
# Configuration
# =================================================
LB = np.array([-100.0, -100.0])
UB = np.array([100.0, 100.0])

START = np.array([-100.0, -100.0])
TARGET = np.array([100.0, 100.0])

D = 30
TOTAL_POINTS = 300

OBSTACLE_COUNTS = [5, 15, 32]

np.random.seed(42)

# =================================================
# Paths
# =================================================
PROJECT_ROOT = Path(__file__).resolve().parents[1]
CSV_FILE = PROJECT_ROOT / "uav_obstacles_normalized.csv"
PLOT_DIR = PROJECT_ROOT / "plots" / "pop_init"
PLOT_DIR.mkdir(parents=True, exist_ok=True)

# =================================================
# Load obstacles from CSV
# =================================================
def load_obstacles(csv_file):
    obstacles = []
    with open(csv_file, newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            obstacles.append(
                (float(row["x"]), float(row["y"]), float(row["r"]))
            )
    return obstacles

ALL_OBSTACLES = load_obstacles(CSV_FILE)

# =================================================
# Geometry helpers
# =================================================
def arc_angle_limits(center, radius, lb, ub, samples=3000):
    angles = np.linspace(0, 2*np.pi, samples)
    xs = center[0] + radius * np.cos(angles)
    ys = center[1] + radius * np.sin(angles)

    mask = (
        (xs >= lb[0]) & (xs <= ub[0]) &
        (ys >= lb[1]) & (ys <= ub[1])
    )

    if not np.any(mask):
        return None, None

    valid = angles[mask]
    return valid.min(), valid.max()

def inside_any_obstacle(x, y, obstacles):
    for cx, cy, r in obstacles:
        if (x - cx)**2 + (y - cy)**2 <= r**2:
            return True
    return False

# =================================================
# Main plotting routine
# =================================================
def plot_case(num_obs):
    obstacles = ALL_OBSTACLES[:num_obs]

    L = np.linalg.norm(TARGET - START)

    arc_data = []
    for k in range(1, D + 1):
        r_k = k * L / (D + 1)
        tmin, tmax = arc_angle_limits(START, r_k, LB, UB)
        if tmin is None:
            continue
        arc_len = r_k * (tmax - tmin)
        arc_data.append((k, r_k, tmin, tmax, arc_len))

    # Gaussian + baseline weighting
    mu = (D + 1) / 2
    sigma = D / 4
    alpha = 0.2

    raw = []
    for k, _, _, _, arc_len in arc_data:
        g = np.exp(-((k - mu)**2) / (2 * sigma**2))
        raw.append(g * arc_len)

    raw = np.array(raw)
    raw /= raw.sum()

    uniform = np.ones_like(raw) / len(raw)
    weights = alpha * uniform + (1 - alpha) * raw
    weights /= weights.sum()

    points_per_arc = np.maximum(
        2, np.round(weights * TOTAL_POINTS).astype(int)
    )

    # -------------------------------------------------
    # Plot
    # -------------------------------------------------
    fig, ax = plt.subplots(figsize=(8, 8))

    ax.add_patch(
        Rectangle(
            LB,
            UB[0] - LB[0],
            UB[1] - LB[1],
            facecolor="#d9f2ff",
            edgecolor="black",
            linewidth=2
        )
    )

    for cx, cy, r in obstacles:
        ax.add_patch(
            Circle((cx, cy), r, facecolor="red", edgecolor="darkred", alpha=0.6)
        )

    ax.plot(
        [START[0], TARGET[0]],
        [START[1], TARGET[1]],
        "--", color="black", linewidth=2
    )

    all_x, all_y = [], []

    for (k, r_k, tmin, tmax, _), Nk in zip(arc_data, points_per_arc):
        theta = np.linspace(tmin, tmax, 400)
        ax.plot(
            START[0] + r_k * np.cos(theta),
            START[1] + r_k * np.sin(theta),
            color="purple", alpha=0.25, linewidth=1
        )

        dtheta = (tmax - tmin) / Nk
        for i in range(Nk):
            th = tmin + (i + 0.5) * dtheta
            x = START[0] + r_k * np.cos(th)
            y = START[1] + r_k * np.sin(th)
            if not inside_any_obstacle(x, y, obstacles):
                all_x.append(x)
                all_y.append(y)

    ax.scatter(all_x, all_y, s=12, c="orange", alpha=0.85, label="Initialized Points")
    ax.scatter(*START, c="green", s=120, marker="o", label="Start")
    ax.scatter(*TARGET, c="blue", s=120, marker="X", label="Target")

    ax.set_xlim(LB[0] - 10, UB[0] + 10)
    ax.set_ylim(LB[1] - 10, UB[1] + 10)
    ax.set_aspect("equal")
    ax.set_title(
        f"Radially Stratified Initialization (OSM Obstacles = {num_obs})",
        fontsize=14
    )
    ax.set_xlabel("X")
    ax.set_ylabel("Y")
    ax.grid(True, linestyle="--", alpha=0.4)
    ax.legend(loc="upper left")

    outfile = PLOT_DIR / f"pop_init_osm_{num_obs}_obstacles.png"
    plt.savefig(outfile, dpi=300, bbox_inches="tight")
    print(f"[OK] Saved: {outfile}")
    plt.show()

# =================================================
# Run all cases
# =================================================
for n in OBSTACLE_COUNTS:
    plot_case(n)
