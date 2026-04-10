import numpy as np
import pandas as pd
from pathlib import Path

BASE = Path("data/output")

FUNCTIONS = [
    "sphere", "schwefel_1_2", "schwefel_2_21", "schwefel_2_22",
    "rosenbrock", "dixon_price", "rastrigin", "ackley"
]

POP_SIZES = ["20", "30", "40", "50", "100"]

RUNS = [f"run_{i}" for i in range(10)]

# ONLY ONE FPGA ALGO REMAINS
FPGA_ALGO = "de_cheb_chaos_fpga"


# ----------------------------
# Safe statistics helper
# ----------------------------
def safe_stats(arr):
    """Return mean, min, std safely even for empty arrays."""
    if arr is None or len(arr) == 0:
        return np.nan, np.nan, np.nan
    return np.mean(arr), np.min(arr), np.std(arr)


# ----------------------------
# Load MATLAB run
# ----------------------------
def load_matlab_run(folder):
    final_cost_path = folder / "final_cost.csv"
    time = None

    if not final_cost_path.exists():
        return None, None

    df = pd.read_csv(final_cost_path)
    final_cost = float(df["value"].iloc[-1])

    log_path = folder / "log.txt"
    if log_path.exists():
        with open(log_path) as f:
            for line in f:
                if "norm_time" in line or "Normalized Time" in line:
                    try:
                        time = float(line.split()[-1])
                    except:
                        time = None
                    break

    return final_cost, time


def collect_matlab_results(matlab_root):
    data = {}

    for pop in POP_SIZES:
        data[pop] = {}
        pop_folder = matlab_root / f"pop_{pop}"

        if not pop_folder.exists():
            continue

        for func in FUNCTIONS:
            func_folder = pop_folder / func
            if not func_folder.exists():
                continue

            finals, times = [], []

            for r in RUNS:
                run_path = func_folder / r
                fval, tval = load_matlab_run(run_path)
                if fval is not None:
                    finals.append(fval)
                if tval is not None:
                    times.append(tval)

            data[pop][func] = {
                "final": np.array(finals),
                "time": np.array(times)
            }

    return data


# ----------------------------
# Load FPGA results (only CHEBYSHEV)
# ----------------------------
def load_fpga_category(folder):
    data = {}

    for pop in POP_SIZES:
        data[pop] = {}
        pop_dir = folder / f"pop_{pop}"
        if not pop_dir.exists():
            continue

        for func in FUNCTIONS:
            func_dir = pop_dir / func
            if not func_dir.exists():
                continue

            finals, times = [], []

            for r in RUNS:
                run_dir = func_dir / r

                final_cost_path = run_dir / "final_cost.csv"
                if final_cost_path.exists():
                    df = pd.read_csv(final_cost_path)
                    finals.append(float(df["value"].iloc[-1]))

                log_path = run_dir / "log.txt"
                if log_path.exists():
                    with open(log_path) as f:
                        for line in f:
                            if "norm_time" in line or "Normalized Time" in line:
                                try:
                                    times.append(float(line.split()[-1]))
                                except:
                                    pass
                                break

            data[pop][func] = {
                "final": np.array(finals),
                "time": np.array(times)
            }

    return data


# ----------------------------
# MAIN
# ----------------------------
def main():

    matlab_root = BASE / "matlab_software_results"
    if not matlab_root.exists():
        print(f"❌ ERROR: MATLAB folder not found: {matlab_root}")
        return

    print(f"Using MATLAB folder: {matlab_root}")

    matlab = collect_matlab_results(matlab_root)

    # Load FPGA CHEBYSHEV only
    fpga = load_fpga_category(BASE / FPGA_ALGO)

    rows = []

    for pop in POP_SIZES:
        for func in FUNCTIONS:

            M = matlab[pop][func]["final"]
            Mt = matlab[pop][func]["time"]

            m_mean, m_best, m_std = safe_stats(M)
            m_time = np.mean(Mt) if len(Mt) > 0 else np.nan

            # FPGA stats
            C = fpga[pop][func]["final"]
            cheb_mean, cheb_best, cheb_std = safe_stats(C)

            rows.append([
                pop, func,
                m_mean, m_best, m_std, m_time,
                cheb_mean, cheb_best, cheb_std
            ])

    df = pd.DataFrame(rows, columns=[
        "Population", "Function",
        "MATLAB_Mean", "MATLAB_Best", "MATLAB_Std", "MATLAB_Time",
        "de_cheb_chaos_fpga_Mean", "de_cheb_chaos_fpga_Best", "de_cheb_chaos_fpga_Std"
    ])

    df.to_excel("MATLAB_FPGA_COMPARISON.xlsx", index=False)
    print("✔ Saved MATLAB_FPGA_COMPARISON.xlsx")


if __name__ == "__main__":
    main()
