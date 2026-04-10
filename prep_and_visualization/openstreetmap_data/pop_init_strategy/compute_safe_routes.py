##  /home/amos/sw_comparables/openstreetmap/osm_v1/pop_init_strategy/compute_safe_routes.py

import numpy as np

from segment_intersects_circle import segment_intersects_circle
from segment_inside_rectangle import segment_inside_rectangle


def compute_safe_routes(search_space, start, target, obstacles, lb, ub):
    """
    Parameters
    ----------
    search_space : ndarray (D, MAX_POINTS, 2)
        Sampled points on each radial arc
    start : tuple (2,)
        Start position (fixed)
    target : tuple (2,)
        Target position (fixed)
    obstacles : list of (cx, cy, r)
        Circular obstacles
    lb : tuple (2,)
        Lower bound of rectangular domain
    ub : tuple (2,)
        Upper bound of rectangular domain

    Returns
    -------
    safe_routes : ndarray (D, MAX_POINTS, MAX_POINTS)
        safe_routes[k, i, j] == True if arc[k-1][j] → arc[k][i] is valid
        For k = 0, j = 0 corresponds to START → arc[0][i]
    safe_to_target : ndarray (MAX_POINTS,)
        safe_to_target[i] == True if arc[D-1][i] → TARGET is valid
    """

    D, MAX_POINTS, _ = search_space.shape

    # ------------------------------------------------
    # Inter-arc connectivity
    # ------------------------------------------------
    safe_routes = np.zeros((D, MAX_POINTS, MAX_POINTS), dtype=np.bool_)

    for k in range(D):
        for i in range(MAX_POINTS):
            xi, yi = search_space[k, i]
            if np.isnan(xi):
                continue

            # ------------------------------------------------
            # First arc: START → arc[0]
            # ------------------------------------------------
            if k == 0:
                safe = True
                for cx, cy, r in obstacles:
                    if segment_intersects_circle(
                        start, (xi, yi), (cx, cy), r
                    ):
                        safe = False
                        break

                if safe and not segment_inside_rectangle(
                    start, (xi, yi), lb, ub
                ):
                    safe = False

                safe_routes[k, i, 0] = safe
                continue

            # ------------------------------------------------
            # Other arcs: arc[k-1] → arc[k]
            # ------------------------------------------------
            for j in range(MAX_POINTS):
                xj, yj = search_space[k - 1, j]
                if np.isnan(xj):
                    continue

                safe = True
                for cx, cy, r in obstacles:
                    if segment_intersects_circle(
                        (xj, yj), (xi, yi), (cx, cy), r
                    ):
                        safe = False
                        break

                if safe and not segment_inside_rectangle(
                    (xj, yj), (xi, yi), lb, ub
                ):
                    safe = False

                safe_routes[k, i, j] = safe

    # ------------------------------------------------
    # Terminal connectivity: arc[D-1] → TARGET
    # ------------------------------------------------
    safe_to_target = np.zeros(MAX_POINTS, dtype=np.bool_)

    for i in range(MAX_POINTS):
        xi, yi = search_space[D - 1, i]
        if np.isnan(xi):
            continue

        safe = True
        for cx, cy, r in obstacles:
            if segment_intersects_circle(
                (xi, yi), target, (cx, cy), r
            ):
                safe = False
                break

        if safe and not segment_inside_rectangle(
            (xi, yi), target, lb, ub
        ):
            safe = False

        safe_to_target[i] = safe

    return safe_routes, safe_to_target
