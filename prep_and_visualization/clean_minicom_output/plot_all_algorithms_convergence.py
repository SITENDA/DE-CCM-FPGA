import pandas as pd
from pathlib import Path
import matplotlib.pyplot as plt
import numpy as np
from pandas import ExcelWriter


BASE = Path("data/output")

FUNCTIONS = [
    "sphere",
    "schwefel_1_2",
    "schwefel_2_21",
    "schwefel_2_22",
    "rosenbrock",
    "dixon_price",
    "rastrigin",
    "ackley",
]

POP_SIZES = ["20", "30", "40", "50", "100"]

# ------------------------------------------------------------
# UPDATED ALGORITHM TABLE (MATLAB + FPGA)
# ------------------------------------------------------------
ALGOS = [
    ("DE",        "DE",        "MATLAB DE"),
    ("BA",        "BA",        "MATLAB BA"),
    ("PSO",       "PSO",       "MATLAB PSO"),
    ("SCA",       "SCA",       "MATLAB SCA"),
    ("GA",        "GA",        "MATLAB GA"),
    ("GSA",       "GSA",       "MATLAB GSA"),
    ("BH",        "BH",        "MATLAB BH"),
    ("DEcheb_matlab", "CICMS", "MATLAB CICMS"),

    # FPGA (NEW NAMES)
    ("DEcheb_fpga",  "de_cheb_chaos_fpga",   "DE-CCM-FPGA")
]


def load_best_cost(path: Path):
    if not path.exists():
        return None
    df = pd.read_csv(path)
    return df["value"].values


def plot_single_function(pop, func_name, matlab_root, outdir):

    plt.figure(figsize=(10, 6))

    colors = [
        "black", "blue", "green", "red", "purple",
        "orange", "cyan", "magenta", "brown"
    ]

    styles = [
        "--", "-", "--", "-.", "-", "--", "-.", "-", "-"
    ]

    for (algo_key, folder, label), color, style in zip(ALGOS, colors, styles):

        # -------------------------
        # MATLAB algorithms
        # -------------------------
        if algo_key in ["DE", "BA", "PSO", "SCA", "GA", "GSA", "BH", "DEcheb_matlab"]:

            algo_folder = folder
            path = matlab_root / f"pop_{pop}" / func_name / algo_folder / "run_1" / "best_cost.csv"

        # -------------------------
        # FPGA algorithms (NEW STRUCTURE)
        # -------------------------
        else:
            path = BASE / folder / f"pop_{pop}" / func_name / "run_1" / "best_cost.csv"

        y = load_best_cost(path)
        if y is None:
            print(f"⚠ Missing data: {label} — pop={pop}, func={func_name}")
            continue

        y = np.array(y) + 1e-12  # avoid log(0)
        plt.plot(y, label=label, color=color, linestyle=style, linewidth=2)

    plt.yscale("log")
    plt.grid(True, which="both", linestyle="--", alpha=0.5)
    plt.xlabel("Generation")
    plt.ylabel("Best Cost (log scale)")
    plt.title(f"Convergence — {func_name} (pop={pop})")
    plt.legend()
    plt.tight_layout()

    save_path = outdir / f"function_{func_name}.pdf"
    plt.savefig(save_path, dpi=300)
    plt.close()

    print(f"✔ Saved {save_path}")


def build_convergence_dataframe(pop, func_name, matlab_root):
    data = {}

    for algo_key, folder, label in ALGOS:

        # MATLAB algorithms
        if algo_key in ["DE", "BA", "PSO", "SCA", "GA", "GSA", "BH", "DEcheb_matlab"]:
            algo_folder = folder
            path = matlab_root / f"pop_{pop}" / func_name / algo_folder / "run_1" / "best_cost.csv"

        # FPGA algorithms
        else:
            path = BASE / folder / f"pop_{pop}" / func_name / "run_1" / "best_cost.csv"

        y = load_best_cost(path)
        if y is None:
            print(f"⚠ Missing data for dataframe: {label}")
            data[label] = None
        else:
            data[label] = np.array(y)

    max_len = max(len(v) for v in data.values() if v is not None)
    df = pd.DataFrame(index=range(max_len))

    for label, arr in data.items():
        df[label] = np.nan if arr is None else pd.Series(arr)

    df.index.name = "generation"
    return df


def main():

    matlab_root = BASE / "matlab_software_results"
    print("Using MATLAB directory:", matlab_root)

    writer = ExcelWriter("CONVERGENCE_DATA.xlsx", engine="xlsxwriter")

    for pop in POP_SIZES:
        outdir = Path(f"plots_convergence_pop_{pop}")
        outdir.mkdir(exist_ok=True)

        for func in FUNCTIONS:

            plot_single_function(pop, func, matlab_root, outdir)

            df = build_convergence_dataframe(pop, func, matlab_root)
            sheet_name = f"pop{pop}_{func}"
            df.to_excel(writer, sheet_name=sheet_name)

            print(f"✔ Saved dataframe to sheet '{sheet_name}'")

    writer.close()
    print("\n🎉 Convergence plots + EXCEL dataset created successfully!\n")


if __name__ == "__main__":
    main()