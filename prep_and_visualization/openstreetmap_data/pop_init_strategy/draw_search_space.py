##/home/amos/sw_comparables/openstreetmap/osm_v1/pop_init_strategy/draw_search_space.py

import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import Rectangle, Circle
from pathlib import Path   # ⬅️ NEW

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

np.random.seed(42)

# -------------------------------------------------
# Output directory (project-root relative)
# -------------------------------------------------
PROJECT_ROOT = Path(__file__).resolve().parents[1]
PLOT_DIR = PROJECT_ROOT / "plots" / "pop_init"
PLOT_DIR.mkdir(parents=True, exist_ok=True)

OUTPUT_FILE = PLOT_DIR / "search_space_with_obstacles.png"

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
# Plot
# -------------------------------------------------
fig, ax = plt.subplots(figsize=(8, 8))

domain = Rectangle(
    LB,
    UB[0] - LB[0],
    UB[1] - LB[1],
    facecolor="#d9f2ff",
    edgecolor="black",
    linewidth=2,
    zorder=0
)
ax.add_patch(domain)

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

ax.scatter(*START, c="green", s=120, marker="o", label="Start (Origin)", zorder=3)
ax.scatter(*TARGET, c="blue", s=120, marker="X", label="Target", zorder=3)

ax.set_xlim(LB[0] - 5, UB[0] + 5)
ax.set_ylim(LB[1] - 5, UB[1] + 5)
ax.set_aspect("equal", adjustable="box")

ax.set_title(
    "UAV Path Planning Search Space\nAllowed Domain and Forbidden Obstacles",
    fontsize=14
)
ax.set_xlabel("X")
ax.set_ylabel("Y")
ax.legend(loc="upper left")
ax.grid(True, linestyle="--", alpha=0.4)

# -------------------------------------------------
# Save figure
# -------------------------------------------------
plt.savefig(OUTPUT_FILE, dpi=300, bbox_inches="tight")
print(f"[OK] Plot saved to: {OUTPUT_FILE}")

plt.show()
