import numpy as np
import pandas as pd
from pathlib import Path
from scipy.stats import ranksums

BASE = Path("data/output")

FUNCTIONS = [
    "sphere", "schwefel_1_2", "schwefel_2_21", "schwefel_2_22",
    "rosenbrock", "dixon_price", "rastrigin", "ackley"
]

POP_SIZES = ["20", "30", "40", "50", "100"]

RUNS = [f"run_{i}" for i in range(10)]   # unified MATLAB + FPGA numbering


def load_final(folder):
    """Load final_cost.csv inside a run directory."""
    path = folder / "final_cost.csv"
    if not path.exists():
        return None
    df = pd.read_csv(path)
    return float(df["value"].iloc[-1])


def collect(root):
    """
    Returns a dict: data[pop][func] = array of final costs (0–9 runs)
    """
    results = {}

    for pop in POP_SIZES:
        results[pop] = {}

        for func in FUNCTIONS:
            vals = []
            for run in RUNS:
                run_path = root / f"pop_{pop}" / func / run
                v = load_final(run_path)
                if v is not None:
                    vals.append(v)

            results[pop][func] = np.array(vals)

    return results


def safe_stats(arr):
    """Return mean and min safely."""
    if len(arr) == 0:
        return np.nan, np.nan
    return float(np.mean(arr)), float(np.min(arr))


def safe_wilcoxon(a, b):
    """Wilcoxon rank-sum requires ≥2 samples each."""
    if len(a) < 2 or len(b) < 2:
        return np.nan
    return ranksums(a, b).pvalue


def main():

    matlab_root = BASE / "matlab_software_results"

    if not matlab_root.exists():
        print(f"❌ MATLAB folder not found: {matlab_root}")
        return

    print(f"Using MATLAB results: {matlab_root}")

    # Load MATLAB + FPGA data
    matlab = collect(matlab_root)
    fpga_cheb = collect(BASE / "de_cheb_chaos_fpga")

    rows = []

    for pop in POP_SIZES:
        for func in FUNCTIONS:

            M = matlab[pop][func]
            C = fpga_cheb[pop][func]

            # Compute statistics
            M_mean, M_best = safe_stats(M)
            C_mean, C_best = safe_stats(C)

            # Wilcoxon: MATLAB vs FPGA
            p_cheb = safe_wilcoxon(M, C)

            rows.append([
                pop, func,
                M_mean, M_best,
                C_mean, C_best,
                p_cheb
            ])

    df = pd.DataFrame(rows, columns=[
        "Population", "Function",
        "MATLAB_mean", "MATLAB_best",
        "de_cheb_chaos_fpga_mean", "de_cheb_chaos_fpga_best",
        "p_value_vs_de_cheb_chaos_fpga"
    ])

    df.to_excel("MATLAB_FPGA_STATISTICS.xlsx", index=False)
    print("✔ Saved MATLAB_FPGA_STATISTICS.xlsx")


if __name__ == "__main__":
    main()
