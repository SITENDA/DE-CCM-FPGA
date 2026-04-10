import numpy as np
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle
from pathlib import Path
import csv

from compute_safe_routes import compute_safe_routes
from search_space_init import load_obstacles

# -------------------------------------------------
# Configuration
# -------------------------------------------------
NUM_INDIVIDUALS = 5
NUM_OBSTACLES = 15

START = np.array([-100.0, -100.0])
TARGET = np.array([100.0, 100.0])

LB = np.array([-100.0, -100.0])
UB = np.array([100.0, 100.0])

DATA_DIR = Path("pop_init_strategy/output")

SEARCH_SPACE_FILE = DATA_DIR / f"search_space_{NUM_OBSTACLES}_obstacles.npy"
SAFE_ROUTES_FILE = DATA_DIR / f"safe_routes_{NUM_OBSTACLES}_obstacles.npy"
SAFE_TO_TARGET_FILE = DATA_DIR / f"safe_to_target_{NUM_OBSTACLES}_obstacles.npy"
CSV_OBSTACLES = "uav_obstacles_normalized.csv"

# -------------------------------------------------
# Load data
# -------------------------------------------------
search_space = np.load(SEARCH_SPACE_FILE)
safe_routes = np.load(SAFE_ROUTES_FILE)
safe_to_target = np.load(SAFE_TO_TARGET_FILE)


obstacles = load_obstacles(CSV_OBSTACLES, NUM_OBSTACLES)

# -------------------------------------------------
# Individual sampler
# -------------------------------------------------
def sample_valid_individual(search_space, safe_routes, safe_to_target):
    D, MAX_POINTS, _ = search_space.shape
    path = []

    # First arc
    valid = np.where(safe_routes[0, :, 0])[0]
    if len(valid) == 0:
        return None
    idx = np.random.choice(valid)
    path.append(search_space[0, idx])
    prev_idx = idx

    # Middle arcs
    for k in range(1, D):
        valid = np.where(safe_routes[k, :, prev_idx])[0]
        if len(valid) == 0:
            return None
        idx = np.random.choice(valid)
        path.append(search_space[k, idx])
        prev_idx = idx

    # Final arc → TARGET
    if not safe_to_target[prev_idx]:
        return None

    return np.array(path)

# -------------------------------------------------
# Plot
# -------------------------------------------------
fig, ax = plt.subplots(figsize=(9, 9))

# Bounding box
ax.add_patch(
    Rectangle(
        LB,
        UB[0] - LB[0],
        UB[1] - LB[1],
        facecolor="#eef7ff",
        edgecolor="black",
        linewidth=2
    )
)

# Obstacles
for cx, cy, r in obstacles:
    ax.add_patch(
        Circle((cx, cy), r, facecolor="red", edgecolor="darkred", alpha=0.6)
    )

# Start & target
ax.scatter(*START, c="green", s=120, marker="o", label="Start")
ax.scatter(*TARGET, c="blue", s=120, marker="X", label="Target")

# -------------------------------------------------
# Draw individuals
# -------------------------------------------------
colors = plt.cm.tab10.colors

num_drawn = 0
attempts = 0
MAX_ATTEMPTS = 1000

while num_drawn < NUM_INDIVIDUALS and attempts < MAX_ATTEMPTS:
    attempts += 1

    path = sample_valid_individual(
        search_space,
        safe_routes,
        safe_to_target
    )

    if path is None:
        continue  # try again

    full_path = np.vstack([START, path, TARGET])

    ax.plot(
        full_path[:, 0],
        full_path[:, 1],
        "-o",
        color=colors[num_drawn % len(colors)],
        linewidth=2,
        markersize=4,
        label=f"Individual {num_drawn + 1}"
    )

    num_drawn += 1


# Formatting
ax.set_xlim(LB[0] - 10, UB[0] + 10)
ax.set_ylim(LB[1] - 10, UB[1] + 10)
ax.set_aspect("equal")
ax.set_title("Random Valid Individuals from Search Space\n(safe_routes constrained)")
ax.set_xlabel("X")
ax.set_ylabel("Y")
ax.grid(True, linestyle="--", alpha=0.4)
ax.legend()

plt.tight_layout()
plt.show()
