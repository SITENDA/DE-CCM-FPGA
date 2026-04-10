import os
import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

BASE_DIR = "from_fpga/final_results"
OUTPUT_DIR = "plots"

os.makedirs(OUTPUT_DIR, exist_ok=True)

# -----------------------------
# Storage
# -----------------------------
normalized_time_records = []
final_fitness_records = []

# -----------------------------
# Iterate POP_SIZE folders
# -----------------------------
for pop_folder in sorted(os.listdir(BASE_DIR)):
    pop_path = os.path.join(BASE_DIR, pop_folder)
    if not os.path.isdir(pop_path):
        continue

    pop_size = int(pop_folder.split("_")[-1])

    fitness_curves = []

    # Create folder
    pop_plot_dir = os.path.join(OUTPUT_DIR, "fitness_curves", pop_folder)
    os.makedirs(pop_plot_dir, exist_ok=True)

    # -----------------------------
    # Iterate RUN folders
    # -----------------------------
    for run_id in sorted(os.listdir(pop_path)):
        run_path = os.path.join(pop_path, run_id)

        results_file = os.path.join(run_path, "RESULTS.CSV")
        run_meta_file = os.path.join(run_path, "RUN.MET")

        if not os.path.exists(results_file):
            continue

        # -----------------------------
        # Load RESULTS
        # -----------------------------
        df = pd.read_csv(results_file)

        # Extract fitness
        fitness = df["FITNESS"].values
        fitness_curves.append(fitness)

        # Final fitness
        final_fitness = fitness[-1]
        final_fitness_records.append([pop_size, int(run_id), final_fitness])

        # -----------------------------
        # Plot per run
        # -----------------------------
        plt.figure()
        plt.plot(df["GEN"], fitness)
        plt.xlabel("Generation")
        plt.ylabel("Fitness")
        plt.title(f"POP {pop_size} - Run {run_id}")
        plt.grid()

        plt.savefig(os.path.join(pop_plot_dir, f"run_{run_id}.png"))
        plt.close()

        # -----------------------------
        # Extract RUN.MET
        # -----------------------------
        with open(run_meta_file, "r") as f:
            lines = f.readlines()

        for line in lines:
            if "Normalized Time" in line:
                value = float(line.split(":")[1])
                normalized_time_records.append([pop_size, int(run_id), value])

    # -----------------------------
    # Aggregated mean curve
    # -----------------------------
    if len(fitness_curves) > 0:
        min_len = min(len(c) for c in fitness_curves)
        trimmed = np.array([c[:min_len] for c in fitness_curves])

        mean_curve = np.mean(trimmed, axis=0)
        std_curve = np.std(trimmed, axis=0)

        plt.figure()
        plt.plot(mean_curve, label="Mean Fitness")
        plt.fill_between(range(min_len),
                         mean_curve - std_curve,
                         mean_curve + std_curve,
                         alpha=0.3)

        plt.xlabel("Generation")
        plt.ylabel("Fitness")
        plt.title(f"Mean Fitness Curve - POP {pop_size}")
        plt.legend()
        plt.grid()

        os.makedirs(os.path.join(OUTPUT_DIR, "aggregated"), exist_ok=True)
        plt.savefig(os.path.join(OUTPUT_DIR, "aggregated", f"mean_fitness_POP_{pop_size}.png"))
        plt.close()

import geopandas as gpd
from shapely.geometry import LineString

# --------------------------------------------------
# Parse MET files
# --------------------------------------------------
def parse_loc_met(file):
    data = {}
    with open(file) as f:
        for line in f:
            if "=" in line:
                k, v = line.strip().split("=")
                data[k] = float(v)
    return data

def parse_rot_met(file):
    data = {}
    with open(file) as f:
        for line in f:
            if "=" in line:
                k, v = line.strip().split("=")
                data[k] = float(v)
    return data


# --------------------------------------------------
# Convert local path → global
# --------------------------------------------------
def local_to_global(path_points, loc, rot):
    offset_x = loc["offset_x"]
    offset_y = loc["offset_y"]
    padding = loc["padding"]

    start_x = rot["start_x"]
    start_y = rot["start_y"]
    cos_t = rot["cos_theta"]
    sin_t = rot["sin_theta"]

    global_points = []

    for (x_l, y_l) in path_points:

        # LOCAL → ROTATED
        x_r = x_l + offset_x - padding
        y_r = y_l + offset_y - padding

        # ROTATED → GLOBAL
        xt = x_r - start_x
        yt = y_r - start_y

        x_g = xt * cos_t + yt * sin_t + start_x
        y_g = -xt * sin_t + yt * cos_t + start_y

        global_points.append((x_g, y_g))

    return global_points


# --------------------------------------------------
# Extract best path (last row)
# --------------------------------------------------
def extract_best_path(results_csv):
    df = pd.read_csv(results_csv)
    best_row = df.iloc[-1]

    path_str = best_row["PATH"]

    points = []
    for p in path_str.split("->"):
        x, y = p.replace("(", "").replace(")", "").split(":")
        points.append((float(x), float(y)))

    return points


# --------------------------------------------------
# MAIN VISUALIZATION
# --------------------------------------------------
def plot_global_paths_clean():

    gpkg_file = "all_keji_obstacles.gpkg"
    gdf = gpd.read_file(gpkg_file)

    # ✅ KEEP ONLY POLYGONS
    gdf = gdf[gdf.geometry.type.isin(["Polygon", "MultiPolygon"])]

    output_base = os.path.join(OUTPUT_DIR, "global_paths_clean")
    os.makedirs(output_base, exist_ok=True)

    for pop_folder in sorted(os.listdir(BASE_DIR)):
        pop_path = os.path.join(BASE_DIR, pop_folder)
        if not os.path.isdir(pop_path):
            continue

        pop_output_dir = os.path.join(output_base, pop_folder)
        os.makedirs(pop_output_dir, exist_ok=True)

        for run_id in sorted(os.listdir(pop_path)):
            run_path = os.path.join(pop_path, run_id)

            results_file = os.path.join(run_path, "RESULTS.CSV")
            loc_file = os.path.join(run_path, "LOC.MET")
            rot_file = os.path.join(run_path, "ROT.MET")

            if not os.path.exists(results_file):
                continue

            # -----------------------------
            # Load transformation
            # -----------------------------
            loc = parse_loc_met(loc_file)
            rot = parse_rot_met(rot_file)

            # -----------------------------
            # Extract best path
            # -----------------------------
            local_path = extract_best_path(results_file)
            global_path = local_to_global(local_path, loc, rot)

            # -----------------------------
            # Plot clean figure
            # -----------------------------
            fig, ax = plt.subplots(figsize=(10, 8))

            # Plot buildings only
            gdf.plot(ax=ax, color='lightgrey', edgecolor='black')

            # Plot path
            xs, ys = zip(*global_path)
            ax.plot(xs, ys, color='red', linewidth=2)

            # Mark start & end
            ax.scatter(xs[0], ys[0], color='green', s=50, label='Start')
            ax.scatter(xs[-1], ys[-1], color='blue', s=50, label='Target')

            ax.set_title(f"{pop_folder} - Run {run_id}")
            ax.set_xlabel("X")
            ax.set_ylabel("Y")
            ax.legend()
            ax.grid(True)

            # Save
            save_path = os.path.join(pop_output_dir, f"run_{run_id}.png")
            plt.savefig(save_path)
            plt.close()

    print("✅ Clean global path plots generated")


def main():
    # =====================================================
    # GLOBAL ANALYSIS
    # =====================================================

    os.makedirs(os.path.join(OUTPUT_DIR, "comparison"), exist_ok=True)
    os.makedirs(os.path.join(OUTPUT_DIR, "tables"), exist_ok=True)

    # -----------------------------
    # Save tables
    # -----------------------------
    df_time = pd.DataFrame(normalized_time_records,
                           columns=["POP_SIZE", "RUN", "NORMALIZED_TIME"])
    df_time.to_csv(os.path.join(OUTPUT_DIR, "tables", "normalized_time.csv"), index=False)

    df_fit = pd.DataFrame(final_fitness_records,
                          columns=["POP_SIZE", "RUN", "FINAL_FITNESS"])
    df_fit.to_csv(os.path.join(OUTPUT_DIR, "tables", "final_fitness.csv"), index=False)

    # -----------------------------
    # Plot Normalized Time
    # -----------------------------
    plt.figure()
    for pop_size in sorted(df_time["POP_SIZE"].unique()):
        subset = df_time[df_time["POP_SIZE"] == pop_size]
        plt.plot(subset["RUN"], subset["NORMALIZED_TIME"], marker='o', label=f"POP {pop_size}")

    plt.xlabel("Run")
    plt.ylabel("Normalized Time")
    plt.title("Normalized Time Across Runs")
    plt.legend()
    plt.grid()

    plt.savefig(os.path.join(OUTPUT_DIR, "comparison", "normalized_time.png"))
    plt.close()

    # -----------------------------
    # Final fitness vs POP_SIZE
    # -----------------------------
    grouped = df_fit.groupby("POP_SIZE")["FINAL_FITNESS"].mean()

    plt.figure()
    grouped.plot(kind='bar')
    plt.ylabel("Final Fitness")
    plt.title("Final Fitness vs Population Size")
    plt.grid()

    plt.savefig(os.path.join(OUTPUT_DIR, "comparison", "final_fitness_vs_popsize.png"))
    plt.close()

    # -----------------------------
    # Boxplot
    # -----------------------------
    plt.figure()
    df_fit.boxplot(column="FINAL_FITNESS", by="POP_SIZE")
    plt.title("Fitness Distribution per Population Size")
    plt.suptitle("")
    plt.xlabel("POP_SIZE")
    plt.ylabel("Fitness")

    plt.savefig(os.path.join(OUTPUT_DIR, "comparison", "boxplot_fitness.png"))
    plt.close()

    print("✅ All plots and tables generated in 'plots/' directory")

    plot_global_paths_clean()

if __name__ == "__main__":
    main()