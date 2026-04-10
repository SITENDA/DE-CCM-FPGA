##  /home/amos/sw_comparables/openstreetmap/osm_v1/pop_init_strategy/search_space_init.py

import numpy as np
from pathlib import Path
import csv

from load_obstacles import load_obstacles


# ============================================================
# Geometry helpers
# ============================================================
def arc_angle_limits(center, radius, lb, ub, samples=3000):
    angles = np.linspace(0, 2 * np.pi, samples)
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
        if (x - cx) ** 2 + (y - cy) ** 2 <= r ** 2:
            return True
    return False


# ============================================================
# Core function: SEARCH SPACE INITIALIZATION
# ============================================================
def search_space_init(
    start,
    target,
    num_obstacles,
    D=30,
    total_points=300,
    bounds_min=-100.0,
    bounds_max=100.0,
    csv_obstacles_path="uav_obstacles_normalized.csv",
    save_dir="pop_init_strategy/output"
):
    """
    Generate a radially stratified, obstacle-aware search space.

    Returns:
        search_space : ndarray of shape (D, MAX_POINTS, 2)
    """

    start = np.asarray(start, dtype=np.float64)
    target = np.asarray(target, dtype=np.float64)

    LB = np.array([bounds_min, bounds_min])
    UB = np.array([bounds_max, bounds_max])

    # --------------------------------------------------------
    # Load obstacles
    # --------------------------------------------------------
    obstacles = load_obstacles(csv_obstacles_path, num_obstacles)

    # --------------------------------------------------------
    # Arc geometry
    # --------------------------------------------------------
    L = np.linalg.norm(target - start)
    arc_data = []

    for k in range(1, D + 1):
        r_k = k * L / (D + 1)
        tmin, tmax = arc_angle_limits(start, r_k, LB, UB)
        if tmin is None:
            arc_data.append(None)
            continue

        arc_len = r_k * (tmax - tmin)
        arc_data.append((r_k, tmin, tmax, arc_len))

    # --------------------------------------------------------
    # Gaussian + baseline weighting
    # --------------------------------------------------------
    mu = (D + 1) / 2
    sigma = D / 4
    alpha = 0.2

    raw_weights = []
    for idx, arc in enumerate(arc_data):
        if arc is None:
            raw_weights.append(0.0)
        else:
            g = np.exp(-((idx + 1 - mu) ** 2) / (2 * sigma ** 2))
            raw_weights.append(g * arc[3])

    raw_weights = np.array(raw_weights)
    raw_weights /= raw_weights.sum()

    uniform = np.ones(D) / D
    weights = alpha * uniform + (1 - alpha) * raw_weights
    weights /= weights.sum()

    points_per_arc = np.maximum(
        2, np.round(weights * total_points).astype(int)
    )

    # --------------------------------------------------------
    # Generate points
    # --------------------------------------------------------
    arc_points = []
    max_points = 0

    for k in range(D):
        arc = arc_data[k]
        Nk = points_per_arc[k]

        if arc is None:
            arc_points.append([])
            continue

        r_k, tmin, tmax, _ = arc
        dtheta = (tmax - tmin) / Nk

        pts = []
        for i in range(Nk):
            th = tmin + (i + 0.5) * dtheta
            x = start[0] + r_k * np.cos(th)
            y = start[1] + r_k * np.sin(th)

            if not inside_any_obstacle(x, y, obstacles):
                pts.append((x, y))

        arc_points.append(pts)
        max_points = max(max_points, len(pts))

    # --------------------------------------------------------
    # Pack into fixed-size matrix (D, MAX_POINTS, 2)
    # --------------------------------------------------------
    search_space = np.full((D, max_points, 2), np.nan, dtype=np.float64)

    for i, pts in enumerate(arc_points):
        for j, (x, y) in enumerate(pts):
            search_space[i, j, 0] = x
            search_space[i, j, 1] = y

    # --------------------------------------------------------
    # Save to disk
    # --------------------------------------------------------
    save_dir = Path(save_dir)
    save_dir.mkdir(parents=True, exist_ok=True)

    npy_path = save_dir / f"search_space_{num_obstacles}_obstacles.npy"
    np.save(npy_path, search_space)

    csv_path = save_dir / f"search_space_{num_obstacles}_obstacles.csv"
    with open(csv_path, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["arc_index", "point_index", "x", "y"])
        for i in range(D):
            for j in range(max_points):
                x, y = search_space[i, j]
                if not np.isnan(x):
                    writer.writerow([i, j, x, y])

    print(f"[OK] Search space saved:")
    print(f" - {npy_path}")
    print(f" - {csv_path}")
    print(f"Shape: {search_space.shape}")

    return search_space
