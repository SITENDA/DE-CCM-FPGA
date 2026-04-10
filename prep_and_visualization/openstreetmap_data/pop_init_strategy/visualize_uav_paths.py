#visualize_uav_paths.py

import re
import matplotlib.pyplot as plt

LOG_FILE = "first_10_individuals.log"

START = (0.0, 0.0)
TARGET = (100.0, 100.0)

# ------------------------------------------------------------
# Parse log file
# ------------------------------------------------------------
def parse_individual_paths(filepath):
    individuals = {}
    current_id = None

    # Example line:
    #   d=03 idx=17 (-12.920, -12.886)
    point_re = re.compile(
        r"d=\d+\s+idx=\d+\s+\((-?\d+\.\d+),\s*(-?\d+\.\d+)\)"
    )

    with open(filepath, "r") as f:
        for line in f:
            line = line.strip()

            if line.startswith("Individual"):
                current_id = int(line.split()[1].replace(":", ""))
                individuals[current_id] = []
                continue

            m = point_re.search(line)
            if m and current_id is not None:
                x = float(m.group(1))
                y = float(m.group(2))
                individuals[current_id].append((x, y))

    return individuals


# ------------------------------------------------------------
# Plot UAV paths
# ------------------------------------------------------------
def plot_paths(individuals):
    plt.figure(figsize=(10, 10))

    cmap = plt.get_cmap("tab10")

    for i, (ind_id, points) in enumerate(individuals.items()):
        xs = [START[0]] + [p[0] for p in points] + [TARGET[0]]
        ys = [START[1]] + [p[1] for p in points] + [TARGET[1]]

        plt.plot(
            xs, ys,
            marker="o",
            linewidth=2,
            markersize=4,
            color=cmap(i % 10),
            label=f"Individual {ind_id}"
        )

    # Start & Target
    plt.scatter(*START, c="black", s=120, marker="s", label="Start (0,0)")
    plt.scatter(*TARGET, c="red", s=120, marker="*", label="Target (100,100)")

    plt.xlabel("X")
    plt.ylabel("Y")
    plt.title("UAV Paths from First 10 Individuals")
    plt.grid(True)
    plt.axis("equal")
    plt.legend(loc="best", fontsize=9, ncol=2)

    plt.savefig(
        "plots/pop_init/uav_paths_first_10.png",
        dpi=300,
        bbox_inches="tight"
    )
    plt.show()
    plt.close()

# ------------------------------------------------------------
# Plot a single UAV path (one individual)
# ------------------------------------------------------------
def plot_single_individual(individuals, individual_id, show_indices=True):
    if individual_id not in individuals:
        raise ValueError(f"Individual {individual_id} not found")

    points = individuals[individual_id]

    xs = [START[0]] + [p[0] for p in points] + [TARGET[0]]
    ys = [START[1]] + [p[1] for p in points] + [TARGET[1]]

    plt.figure(figsize=(8, 8))

    plt.plot(
        xs, ys,
        marker="o",
        linewidth=2.5,
        markersize=6,
        color="tab:blue",
        label=f"Individual {individual_id}"
    )

    # Optional waypoint indices
    if show_indices:
        for i, (x, y) in enumerate(points):
            plt.text(x, y, str(i), fontsize=8, color="black")

    # Start & Target
    plt.scatter(*START, c="black", s=140, marker="s", label="Start (0,0)")
    plt.scatter(*TARGET, c="red", s=160, marker="*", label="Target (100,100)")

    plt.xlabel("X")
    plt.ylabel("Y")
    plt.title(f"UAV Path — Individual {individual_id}")
    plt.grid(True)
    plt.axis("equal")
    plt.legend()

    plt.tight_layout()

    plt.savefig(
        f"plots/pop_init/uav_path_individual_{individual_id}.png",
        dpi=300,
        bbox_inches="tight"
    )
    plt.show()
    plt.close()

# ------------------------------------------------------------
# Main
# ------------------------------------------------------------
if __name__ == "__main__":
    individuals = parse_individual_paths(LOG_FILE)

    print(f"[OK] Parsed {len(individuals)} individuals")
    for k, v in individuals.items():
        print(f"  Individual {k}: {len(v)} waypoints")

    # Plot all individuals together
    plot_paths(individuals)

    # --------------------------------------------------------
    # Plot ONE individual for clarity (change ID as needed)
    # --------------------------------------------------------
    plot_single_individual(
        individuals,
        individual_id=0,      # ← choose 0–9
        show_indices=True
    )

