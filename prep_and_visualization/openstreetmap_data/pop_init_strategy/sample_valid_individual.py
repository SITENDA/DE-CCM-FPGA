import numpy as np

def sample_valid_individual(search_space, safe_routes):
    """
    Returns a list of (x, y) points forming a valid individual path.
    """
    D, MAX_POINTS, _ = search_space.shape

    path_points = []

    # ---- First arc ----
    valid_indices = np.where(safe_routes[0, :, 0])[0]
    if len(valid_indices) == 0:
        return None

    idx = np.random.choice(valid_indices)
    path_points.append(search_space[0, idx])

    prev_idx = idx

    # ---- Remaining arcs ----
    for k in range(1, D):
        valid_indices = np.where(safe_routes[k, :, prev_idx])[0]
        if len(valid_indices) == 0:
            return None

        idx = np.random.choice(valid_indices)
        path_points.append(search_space[k, idx])
        prev_idx = idx

    return np.array(path_points)
