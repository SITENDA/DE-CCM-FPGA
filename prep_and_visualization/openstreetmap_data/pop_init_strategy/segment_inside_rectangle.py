##  /home/amos/sw_comparables/openstreetmap/osm_v1/pop_init_strategy/segment_inside_rectangle.py

def _orientation(a, b, c):
    """
    Returns:
        0 -> colinear
        1 -> clockwise
        2 -> counterclockwise
    """
    val = (b[1] - a[1]) * (c[0] - b[0]) - (b[0] - a[0]) * (c[1] - b[1])
    if abs(val) < 1e-12:
        return 0
    return 1 if val > 0 else 2


def _on_segment(a, b, c):
    """
    Check if point b lies on segment a-c
    """
    return (
        min(a[0], c[0]) <= b[0] <= max(a[0], c[0]) and
        min(a[1], c[1]) <= b[1] <= max(a[1], c[1])
    )


def segments_intersect(p1, p2, q1, q2):
    """
    Returns True if line segments p1-p2 and q1-q2 intersect
    """
    o1 = _orientation(p1, p2, q1)
    o2 = _orientation(p1, p2, q2)
    o3 = _orientation(q1, q2, p1)
    o4 = _orientation(q1, q2, p2)

    # General case
    if o1 != o2 and o3 != o4:
        return True

    # Special cases (colinear)
    if o1 == 0 and _on_segment(p1, q1, p2):
        return True
    if o2 == 0 and _on_segment(p1, q2, p2):
        return True
    if o3 == 0 and _on_segment(q1, p1, q2):
        return True
    if o4 == 0 and _on_segment(q1, p2, q2):
        return True

    return False


def segment_inside_rectangle(p1, p2, lb, ub):
    """
    Returns True if the entire segment p1-p2 lies inside
    the axis-aligned rectangle [lb, ub].
    """
    x1, y1 = p1
    x2, y2 = p2

    # ------------------------------------------------
    # Endpoints must be inside
    # ------------------------------------------------
    if not (lb[0] <= x1 <= ub[0] and lb[1] <= y1 <= ub[1]):
        return False
    if not (lb[0] <= x2 <= ub[0] and lb[1] <= y2 <= ub[1]):
        return False

    # ------------------------------------------------
    # Rectangle edges
    # ------------------------------------------------
    edges = [
        ((lb[0], lb[1]), (ub[0], lb[1])),  # bottom
        ((ub[0], lb[1]), (ub[0], ub[1])),  # right
        ((ub[0], ub[1]), (lb[0], ub[1])),  # top
        ((lb[0], ub[1]), (lb[0], lb[1])),  # left
    ]

    for e1, e2 in edges:
        if segments_intersect(p1, p2, e1, e2):
            # touching exactly at endpoints is allowed
            if p1 == e1 or p1 == e2 or p2 == e1 or p2 == e2:
                continue
            return False

    return True
