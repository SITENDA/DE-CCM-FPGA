import matplotlib.pyplot as plt

from waypoints_and_regions import get_side_of_line_determinant


def verify_real_data_constraints():
    # --- YOUR REAL DATA ---
    p_0 = (13372270.177443206, 4300858.2231695475)
    p_m1 = (13372277.15043681, 4300823.3790633315)
    p_p1 = (13372354.587190364, 4300879.257721668)
    p_parent = (13372271.020536378, 4300857.685402029)

    # Calculate Obstacle Side (The "Forbidden" Side)
    forbidden_side_1 = get_side_of_line_determinant(p_m1, p_0, p_parent)
    forbidden_side_2 = get_side_of_line_determinant(p_0, p_p1, p_parent)

    print(f"Logic Setup (Obstacle Position):")
    print(f"  Forbidden Side Road 1: {forbidden_side_1}")
    print(f"  Forbidden Side Road 2: {forbidden_side_2}\n")

    # --- ADJUSTED TEST POINTS ---
    test_points = {
        "Directly on Road 1": (13372273.66, 4300840.80),
        "Safe Sky (West)": (13372250.0, 4300860.0),
        "Inside Obstacle (Deep)": (13372273.0, 4300855.0),  # Adjusted to be in the 'V' wedge
        "Along Road 2": (13372312.0, 4300868.0)
    }

    plt.figure(figsize=(10, 10))
    plt.plot([p_m1[0], p_0[0]], [p_m1[1], p_0[1]], 'b-', lw=3, label='Road 1')
    plt.plot([p_0[0], p_p1[0]], [p_0[1], p_p1[1]], 'c-', lw=3, label='Road 2')
    plt.scatter(*p_0, color='blue', s=200, label='Waypoint (p_0)', zorder=5)
    plt.scatter(*p_parent, color='red', marker='X', s=200, label='Obstacle Corner', zorder=5)

    for label, p_test in test_points.items():
        res_1 = get_side_of_line_determinant(p_m1, p_0, p_test)
        res_2 = get_side_of_line_determinant(p_0, p_p1, p_test)

        # A point is only blocked if it's on the forbidden side of BOTH lines
        # (This defines the interior of the corner)
        is_blocked_1 = (res_1 == forbidden_side_1 and res_1 != 0)
        is_blocked_2 = (res_2 == forbidden_side_2 and res_2 != 0)

        # CORRECTED LOGIC: Safe if NOT (Blocked1 AND Blocked2)
        is_safe = not (is_blocked_1 and is_blocked_2)

        print(f"Testing: {label}")
        print(f"  Side 1: {'Forbidden' if is_blocked_1 else 'Safe'}")
        print(f"  Side 2: {'Forbidden' if is_blocked_2 else 'Safe'}")
        print(f"  RESULT: {'✅ SAFE' if is_safe else '❌ BLOCKED'}\n")

        color = 'green' if is_safe else 'red'
        plt.scatter(*p_test, color=color, s=120, edgecolors='black', zorder=6)
        plt.text(p_test[0] + 1, p_test[1] + 1, f"{label}\n{'SAFE' if is_safe else 'BLOCKED'}", fontsize=8)

    plt.xlim(p_0[0] - 30, p_0[0] + 50);
    plt.ylim(p_0[1] - 40, p_0[1] + 40)
    plt.title("Corrected Convex Corner Logic: Safe if at least one side is clear")
    plt.legend();
    plt.grid(True, linestyle=':', alpha=0.6)
    plt.gca().set_aspect('equal')
    plt.show()


if __name__ == "__main__":
    verify_real_data_constraints()