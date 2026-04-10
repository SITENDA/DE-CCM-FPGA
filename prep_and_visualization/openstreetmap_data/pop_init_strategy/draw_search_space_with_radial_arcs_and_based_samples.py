
##  /home/amos/sw_comparables/openstreetmap/osm_v1/pop_init_strategy/draw_search_space_with_radial_arcs_and_based_samples.py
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

D = 30                # number of arcs
TOTAL_POINTS = 300    # total population size

np.random.seed(42)

# -------------------------------------------------
# Output directory
# -------------------------------------------------
PROJECT_ROOT = Path(__file__).resolve().parents[1]
PLOT_DIR = PROJECT_ROOT / "plots" / "pop_init"
PLOT_DIR.mkdir(parents=True, exist_ok=True)

OUTPUT_FILE = PLOT_DIR / "search_space_with_arcs_and_based_samples.png"

# -------------------------------------------------
# Generate obstacles
# -------------------------------------------------
obstacles = []
for _ in range(NUM_OBSTACLES):
    r = np.random.uniform(MIN_RADIUS, MAX_RADIUS)
    cx = np.random.uniform(LB[0] + r, UB[0] - r)
    cy = np.random.uniform(LB[1] + r, UB[1] - r)
    obstacles.append((cx, cy, r))

# -------------------------------------------------
# Geometry helpers
# -------------------------------------------------
def arc_angle_limits(center, radius, lb, ub, num_samples=3000):
    angles = np.linspace(0, 2*np.pi, num_samples)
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

def is_inside_obstacle(x, y, obstacles):
    for cx, cy, r in obstacles:
        if (x - cx)**2 + (y - cy)**2 <= r**2:
            return True
    return False

# -------------------------------------------------
# Compute arc geometry
# -------------------------------------------------
L = np.linalg.norm(TARGET - START)

arc_data = []

for k in range(1, D + 1):
    r_k = k * L / (D + 1)
    tmin, tmax = arc_angle_limits(START, r_k, LB, UB)

    if tmin is None:
        continue

    arc_length = r_k * (tmax - tmin)
    arc_data.append((k, r_k, tmin, tmax, arc_length))

# -------------------------------------------------
# Gaussian weighting across arcs
# -------------------------------------------------
# -------------------------------------------------
# Improved weighting: baseline + Gaussian
# -------------------------------------------------
mu = (D + 1) / 2
sigma = D / 4          # widened bell
alpha = 0.2            # baseline mass (20%)

raw_weights = []

for k, _, _, _, arc_len in arc_data:
    g = np.exp(-((k - mu)**2) / (2 * sigma**2))
    raw_weights.append(g * arc_len)

raw_weights = np.array(raw_weights)
raw_weights /= raw_weights.sum()

# Mix with uniform distribution
uniform = np.ones_like(raw_weights) / len(raw_weights)

weights = alpha * uniform + (1 - alpha) * raw_weights
weights /= weights.sum()

# Allocate points
points_per_arc = np.maximum(
    2, np.round(weights * TOTAL_POINTS).astype(int)
)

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
        linewidth=2
    )
)

# Obstacles
for cx, cy, r in obstacles:
    ax.add_patch(
        Circle((cx, cy), r, facecolor="red", edgecolor="darkred", alpha=0.6)
    )

# Reference path
ax.plot(
    [START[0], TARGET[0]],
    [START[1], TARGET[1]],
    "--", color="black", linewidth=2
)

# -------------------------------------------------
# Draw arcs + sample points
# -------------------------------------------------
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

        if not is_inside_obstacle(x, y, obstacles):
            all_x.append(x)
            all_y.append(y)

# Sample points
ax.scatter(all_x, all_y, s=12, c="orange", alpha=0.85, label="Initialized Points")

# Start / Target
ax.scatter(*START, c="green", s=120, marker="o", label="Start")
ax.scatter(*TARGET, c="blue", s=120, marker="X", label="Target")

# Formatting
ax.set_xlim(LB[0] - 5, UB[0] + 5)
ax.set_ylim(LB[1] - 5, UB[1] + 5)
ax.set_aspect("equal")
ax.set_title(
    "Radially Stratified Population Initialization\nGaussian-Weighted Arc Sampling",
    fontsize=14
)
ax.set_xlabel("X")
ax.set_ylabel("Y")
ax.grid(True, linestyle="--", alpha=0.4)
ax.legend(loc="upper left")

plt.savefig(OUTPUT_FILE, dpi=300, bbox_inches="tight")
print(f"[OK] Plot saved to: {OUTPUT_FILE}")

plt.show()
