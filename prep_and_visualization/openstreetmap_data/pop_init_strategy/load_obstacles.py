# ============================================================
# Helper: load normalized obstacles from CSV
# ============================================================
import csv


def load_obstacles(csv_path, num_obstacles):
    obstacles = []
    with open(csv_path, newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            obstacles.append(
                (float(row["x"]), float(row["y"]), float(row["r"]))
            )
    return obstacles[:num_obstacles]