##/home/amos/sw_comparables/openstreetmap/osm_v1/pop_init_strategy/draw_search_space_with_radial_arcs.py

import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import Rectangle, Circle
from pathlib import Path

# -------------------------------------------------
# Configuration
# -------------------------------------------------
LB = np.array([0.0, 0.0])
UB = np.array([100.0, 100.0])

START = np.array([0.0, 0.0])
TARGET = np.array([100.0, 100.0])

NUM_OBSTACLES = 15
MIN_RADIUS = 3.0
MAX_RADIUS = 10.0

D = 30  # number of radial arcs

np.random.seed(42)

# -------------------------------------------------
# Output directory
# -------------------------------------------------
PROJECT_ROOT = Path(__file__).resolve().parents[1]
PLOT_DIR = PROJECT_ROOT / "plots" / "pop_init"
PLOT_DIR.mkdir(parents=True, exist_ok=True)

OUTPUT_FILE = PLOT_DIR / "search_space_with_radial_arcs.png"

# -------------------------------------------------
# Generate random obstacles
# -------------------------------------------------
obstacles = []

for _ in range(NUM_OBSTACLES):
    r = np.random.uniform(MIN_RADIUS, MAX_RADIUS)
    cx = np.random.uniform(LB[0] + r, UB[0] - r)
    cy = np.random.uniform(LB[1] + r, UB[1] - r)
    obstacles.append((cx, cy, r))

# -------------------------------------------------
# Compute reference path length
# -------------------------------------------------
L = np.linalg.norm(TARGET - START)

# -------------------------------------------------
# Helper: compute angular limits of arc inside rectangle
# -------------------------------------------------
def arc_angle_limits(center, radius, lb, ub, num_samples=2000):
    """
    Approximate valid angular interval where the arc lies inside the rectangle.
    """
    angles = np.linspace(0, 2 * np.pi, num_samples)
    xs = center[0] + radius * np.cos(angles)
    ys = center[1] + radius * np.sin(angles)

    mask = (
        (xs >= lb[0]) & (xs <= ub[0]) &
        (ys >= lb[1]) & (ys <= ub[1])
    )

    if not np.any(mask):
        return None, None

    valid_angles = angles[mask]
    return valid_angles.min(), valid_angles.max()

# -------------------------------------------------
# Plot
# -------------------------------------------------
fig, ax = plt.subplots(figsize=(8, 8))

# Bounding rectangle
ax.add_patch(
    Rectangle(
        LB,
        UB[0] - LB[0],
        UB[1] - LB[1],
        facecolor="#d9f2ff",
        edgecolor="black",
        linewidth=2,
        zorder=0
    )
)

# Obstacles
for cx, cy, r in obstacles:
    ax.add_patch(
        Circle(
            (cx, cy),
            r,
            facecolor="red",
            edgecolor="darkred",
            alpha=0.6,
            zorder=2
        )
    )

# Reference straight path
ax.plot(
    [START[0], TARGET[0]],
    [START[1], TARGET[1]],
    linestyle="--",
    color="black",
    linewidth=2,
    label="Reference Path",
    zorder=3
)

# -------------------------------------------------
# Draw radial arcs
# -------------------------------------------------
for k in range(1, D + 1):
    r_k = k * L / (D + 1)

    theta_min, theta_max = arc_angle_limits(START, r_k, LB, UB)
    if theta_min is None:
        continue

    theta = np.linspace(theta_min, theta_max, 400)
    x = START[0] + r_k * np.cos(theta)
    y = START[1] + r_k * np.sin(theta)

    ax.plot(
        x,
        y,
        color="purple",
        alpha=0.35,
        linewidth=1,
        zorder=1
    )

# Start & target
ax.scatter(*START, c="green", s=120, marker="o", label="Start (Origin)", zorder=4)
ax.scatter(*TARGET, c="blue", s=120, marker="X", label="Target", zorder=4)

# Formatting
ax.set_xlim(LB[0] - 5, UB[0] + 5)
ax.set_ylim(LB[1] - 5, UB[1] + 5)
ax.set_aspect("equal", adjustable="box")

ax.set_title(
    "Radially Stratified Search Space\nBounding Domain, Obstacles, and Sampling Arcs",
    fontsize=14
)
ax.set_xlabel("X")
ax.set_ylabel("Y")
ax.legend(loc="upper left")
ax.grid(True, linestyle="--", alpha=0.4)

# Save
plt.savefig(OUTPUT_FILE, dpi=300, bbox_inches="tight")
print(f"[OK] Plot saved to: {OUTPUT_FILE}")

plt.show()
