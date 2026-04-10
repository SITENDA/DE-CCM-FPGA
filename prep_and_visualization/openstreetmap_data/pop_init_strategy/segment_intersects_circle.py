##  /home/amos/sw_comparables/openstreetmap/osm_v1/pop_init_strategy

import numpy as np


def segment_intersects_circle(p1, p2, center, radius):
    """
    Returns True if line segment p1-p2 intersects the circle.
    """
    p1 = np.array(p1)
    p2 = np.array(p2)
    c = np.array(center)

    d = p2 - p1
    f = p1 - c

    a = np.dot(d, d)
    b = 2 * np.dot(f, d)
    c_val = np.dot(f, f) - radius**2

    discriminant = b*b - 4*a*c_val
    if discriminant < 0:
        return False  # no intersection

    discriminant = np.sqrt(discriminant)
    t1 = (-b - discriminant) / (2*a)
    t2 = (-b + discriminant) / (2*a)

    return (0 <= t1 <= 1) or (0 <= t2 <= 1)
