from pathlib import Path
import numpy as np
import pandas as pd

BASE = Path("data/output")

FUNCTIONS = [
    "sphere", "schwefel_1_2", "schwefel_2_21", "schwefel_2_22",
    "rosenbrock", "dixon_price", "rastrigin", "ackley"
]

# Only one FPGA algorithm now
CATEGORY = "de_cheb_chaos_fpga"
CATEGORY_LABEL = "DE-CCM-FPGA"

POP_SIZES = ["20", "30", "40", "50", "100"]


# ------------------------------
# Load helpers
# ------------------------------
def load_final_cost(run_folder):
    path = run_folder / "final_cost.csv"
    if not path.exists():
        return None
    df = pd.read_csv(path)
    return float(df["value"].iloc[-1])


def load_time(run_folder):
    log_path = run_folder / "log.txt"
    if not log_path.exists():
        return None

    for line in open(log_path, "r"):
        if "norm_time:" in line or "Normalized Time" in line:
            try:
                return float(line.split()[-1])
            except:
                return None
    return None


# ------------------------------
# Collect FPGA data
# ------------------------------
def collect_fpga_data(category_dir):
    """
    Returns:
        data[pop][func] = { "final": ndarray, "time": ndarray }
    """
    data = {}

    for pop in POP_SIZES:
        pop_dir = category_dir / f"pop_{pop}"
        if not pop_dir.exists():
            continue

        data[pop] = {}

        for func in FUNCTIONS:
            func_dir = pop_dir / func
            if not func_dir.exists():
                continue

            final_values = []
            time_values = []

            for run_id in range(10):  # runs run_0 ... run_9
                run_dir = func_dir / f"run_{run_id}"
                if not run_dir.exists():
                    continue

                fval = load_final_cost(run_dir)
                tval = load_time(run_dir)

                if fval is not None:
                    final_values.append(fval)
                if tval is not None:
                    time_values.append(tval)

            data[pop][func] = {
                "final": np.array(final_values),
                "time": np.array(time_values)
            }

    return data


# ------------------------------
# Main statistical analysis
# ------------------------------
def analyze_full():
    fpga_data = collect_fpga_data(BASE / CATEGORY)

    excel_rows = []

    for pop in POP_SIZES:
        for func in FUNCTIONS:

            if pop not in fpga_data or func not in fpga_data[pop]:
                continue

            vals = fpga_data[pop][func]["final"]
            times = fpga_data[pop][func]["time"]

            if len(vals) == 0:
                continue

            mean_val = np.mean(vals)
            best_val = np.min(vals)
            std_val = np.std(vals)
            mean_time = np.mean(times) if len(times) > 0 else None

            excel_rows.append([
                pop, func,
                mean_val, best_val, std_val, mean_time
            ])

    df = pd.DataFrame(excel_rows, columns=[
        "Population", "Function",
        f"{CATEGORY_LABEL}_Mean",
        f"{CATEGORY_LABEL}_Best",
        f"{CATEGORY_LABEL}_Std",
        f"{CATEGORY_LABEL}_Time",
    ])

    out_xls = "FPGA_FULL_STATISTICS.xlsx"
    df.to_excel(out_xls, index=False)
    print(f"✔ Saved single-FPGA Excel summary: {out_xls}")


def main():
    analyze_full()
    print("\n🎉 FPGA-only analysis complete (no hybrid).")


if __name__ == "__main__":
    main()
