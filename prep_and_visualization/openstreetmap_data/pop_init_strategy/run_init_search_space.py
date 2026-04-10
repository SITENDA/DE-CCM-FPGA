##  /home/amos/sw_comparables/openstreetmap/osm_v1/pop_init_strategy/run_init_search_space.py

import numpy as np
from pathlib import Path

from compute_safe_routes import compute_safe_routes
from search_space_init import search_space_init, load_obstacles

# -------------------------------------------------
# Paths
# -------------------------------------------------
save_dir = Path("pop_init_strategy/output")
save_dir.mkdir(parents=True, exist_ok=True)

# -------------------------------------------------
# Configuration
# -------------------------------------------------
start = (-100.0, -100.0)
target = (100.0, 100.0)
LB = (-100.0, -100.0)
UB = (100.0, 100.0)

num_obstacles = 15
csv_obstacles_path = "uav_obstacles_normalized.csv"

# -------------------------------------------------
# Generate search space
# -------------------------------------------------
search_space = search_space_init(
    start=start,
    target=target,
    num_obstacles=num_obstacles
)

# -------------------------------------------------
# Compute safe routes
# -------------------------------------------------
obstacles = load_obstacles(csv_obstacles_path, num_obstacles)

safe_routes, safe_to_target = compute_safe_routes(
    search_space=search_space,
    start=start,
    target=target,
    obstacles=obstacles,
    lb=LB,
    ub=UB
)

# -------------------------------------------------
# Save safe routes
# -------------------------------------------------
np.save(save_dir / f"safe_routes_{num_obstacles}_obstacles.npy", safe_routes)
np.save(save_dir / f"safe_to_target_{num_obstacles}_obstacles.npy", safe_to_target)

print("[OK] safe_routes saved")
print(f" - shape: {safe_routes.shape}")

# Inspect first arcs
print("\nFirst 3 arcs of search_space:")
print(search_space[:3])
