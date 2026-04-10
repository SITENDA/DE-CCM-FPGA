import pandas as pd
import numpy as np
from scipy.stats import ranksums
from pathlib import Path

BASE = Path("data/output")

# MATLAB software algorithms
MATLAB_ALGOS = ["PSO", "DE", "GA", "GSA", "BA", "BH", "SCA", "CICMS"]

# FPGA algorithm
FPGA_ALGO = "de_cheb_chaos_fpga"

# All algorithms
ALL_ALGOS = MATLAB_ALGOS + [FPGA_ALGO]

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

# -----------------------------------------------------------
# DISPLAY NAMES / SHORT FORMS
# -----------------------------------------------------------
ALGO_SHORT_NAMES = {
    "PSO": "PSO",
    "DE": "DE",
    "GA": "GA",
    "GSA": "GSA",
    "BA": "BA",
    "BH": "BH",
    "SCA": "SCA",
    "CICMS": "CICMS",
    "de_cheb_chaos_fpga": "DE-CCM-FPGA",
}

FUNCTION_SHORT_NAMES = {
    "sphere": "Sphere",
    "schwefel_1_2": "Schwefel 1.2",
    "schwefel_2_21": "Schwefel 2.21",
    "schwefel_2_22": "Schwefel 2.22",
    "rosenbrock": "Rosenbrock",
    "dixon_price": "Dixon-Price",
    "rastrigin": "Rastrigin",
    "ackley": "Ackley",
}

# -----------------------------------------------------------
# FUNCTION PAIRS PER POPULATION (FOR COMBINED TABLE)
# -----------------------------------------------------------
POP_FUNCTION_PAIRS = {
    "20": ("rastrigin", "schwefel_1_2"),
    "30": ("ackley", "schwefel_2_21"),
    "40": ("rosenbrock", "schwefel_2_22"),
    "50": ("dixon_price", "sphere"),
    "100": ("rastrigin", "schwefel_1_2"),
}

# -----------------------------------------------------------
# HELPERS
# -----------------------------------------------------------
def latex_escape(text: str) -> str:
    return (
        str(text)
        .replace("\\", r"\textbackslash{}")
        .replace("_", r"\_")
        .replace("%", r"\%")
        .replace("&", r"\&")
        .replace("#", r"\#")
        .replace("$", r"\$")
        .replace("{", r"\{")
        .replace("}", r"\}")
    )

def fmt_sci(x):
    """Scientific notation (5 significant figures)"""
    if pd.isna(x):
        return "--"
    return f"{float(x):.5e}"


def fmt_fixed(x):
    """Fixed-point (3 decimal places)"""
    if pd.isna(x):
        return "--"
    return f"{float(x):.3f}"

def df_to_latex_table(df: pd.DataFrame, caption: str, label: str) -> str:
    lines = []
    lines.append(r"\begin{table*}[htbp]")
    lines.append(r"\centering")
    lines.append(rf"\caption{{{caption}}}")
    lines.append(rf"\label{{{label}}}")
    lines.append(r"\resizebox{\textwidth}{!}{%")
    lines.append(r"\begin{tabular}{lrrrrr}")
    lines.append(r"\toprule")
    lines.append(r"Algorithm & Mean & Best & Std & Mean Time & $p$-value \\")
    lines.append(r"\midrule")

    for _, row in df.iterrows():
        lines.append(
            f"{latex_escape(row['Algorithm'])} & "
            f"{fmt_sci(row['Mean'])} & "
            f"{fmt_fixed(row['Best'])} & "
            f"{fmt_fixed(row['Std'])} & "
            f"{fmt_fixed(row['Mean_Time'])} & "
            f"{fmt_sci(row['p_value_vs_fpga'])} \\\\"
        )

    lines.append(r"\bottomrule")
    lines.append(r"\end{tabular}%")
    lines.append(r"}")
    lines.append(r"\end{table*}")
    return "\n".join(lines)


def df_to_word_ready_latex(df: pd.DataFrame, caption: str) -> str:
    lines = []
    lines.append(r"\documentclass{article}")
    lines.append(r"\usepackage{amsmath}")
    lines.append(r"\begin{document}")
    lines.append("")
    lines.append(rf"\section*{{Table: {caption}}}")
    lines.append("")
    lines.append(r"\begin{center}")
    lines.append(r"\begin{tabular}{|l|r|r|r|r|r|}")
    lines.append(r"\hline")
    lines.append(r"Algorithm & Mean & Best & Std & Mean Time & $p$-value \\")
    lines.append(r"\hline")

    for _, row in df.iterrows():
        lines.append(
            f"{latex_escape(row['Algorithm'])} & "
            f"{fmt_sci(row['Mean'])} & "
            f"{fmt_fixed(row['Best'])} & "
            f"{fmt_fixed(row['Std'])} & "
            f"{fmt_fixed(row['Mean_Time'])} & "
            f"{fmt_sci(row['p_value_vs_fpga'])} \\\\"
        )

    lines.append(r"\hline")
    lines.append(r"\end{tabular}")
    lines.append(r"\end{center}")
    lines.append("")
    lines.append(rf"\textbf{{Table:}} {caption}")
    lines.append("")
    lines.append(r"\end{document}")

    return "\n".join(lines)

def generate_combined_table(matlab_root):
    lines = []

    lines.append(r"\begin{table*}[htbp!]")
    lines.append(r"\centering")
    lines.append(r"\caption{Statistical comparison of optimization results across selected benchmark functions and population sizes.}")
    lines.append(r"\label{tab:all_populations_combined}")
    lines.append(r"\scriptsize")
    lines.append(r"\setlength{\tabcolsep}{4pt}")
    lines.append(r"\renewcommand{\arraystretch}{0.95}")
    lines.append(r"\begin{tabular}{|l|rrrrr|rrrrr|}")

    for pop in POP_SIZES:
        f1, f2 = POP_FUNCTION_PAIRS[pop]

        df1 = compute_statistics(pop, f1, matlab_root)
        df2 = compute_statistics(pop, f2, matlab_root)

        name1 = FUNCTION_SHORT_NAMES[f1]
        name2 = FUNCTION_SHORT_NAMES[f2]

        # Header
        lines.append(r"\hline")
        lines.append(
            r"\multirow{3}{*}{Algorithm} & \multicolumn{10}{c|}{\textbf{Population Size = " + pop + r"}} \\ \cline{2-11}"
        )
        lines.append(
            f"& \\multicolumn{{5}}{{c|}}{{{name1}}} & \\multicolumn{{5}}{{c|}}{{{name2}}} \\\\ \\cline{{2-11}}"
        )
        lines.append(
            r"& Mean & Best & Std & Time & $p$-value & Mean & Best & Std & Time & $p$-value \\"
        )
        lines.append(r"\hline")

        # Rows
        for i in range(len(df1)):
            row1 = df1.iloc[i]
            row2 = df2.iloc[i]

            algo_name = row1["Algorithm"]

            if algo_name == "DE-CCM-FPGA":
                algo_cell = r"\makecell{DE-CCM\\FPGA}"
            else:
                algo_cell = latex_escape(algo_name)

            lines.append(
                f"{algo_cell} & "
                f"{fmt_sci(row1['Mean'])} & "
                f"{fmt_fixed(row1['Best'])} & "
                f"{fmt_fixed(row1['Std'])} & "
                f"{fmt_fixed(row1['Mean_Time'])} & "
                f"{fmt_sci(row1['p_value_vs_fpga'])} & "
                f"{fmt_sci(row2['Mean'])} & "
                f"{fmt_fixed(row2['Best'])} & "
                f"{fmt_fixed(row2['Std'])} & "
                f"{fmt_fixed(row2['Mean_Time'])} & "
                f"{fmt_sci(row2['p_value_vs_fpga'])} \\\\"
            )

    lines.append(r"\hline")
    lines.append(r"\end{tabular}")
    lines.append(r"\end{table*}")

    return "\n".join(lines)



# -----------------------------------------------------------
# LOAD FINAL COST AND TIME
# -----------------------------------------------------------
def load_final_costs(path):
    """Reads final_cost.csv and extracts the value."""
    if not path.exists():
        return None
    df = pd.read_csv(path)
    return float(df["value"].iloc[0])

def load_time_from_log(path):
    """Reads time_sec or Time (Seconds) from log.txt."""
    if not path.exists():
        return None
    with open(path, "r") as f:
        for line in f:
            if "time_sec" in line:
                return float(line.split(":")[1].strip())
            if "Time (Seconds)" in line:
                return float(line.split(":")[1].strip())
    return None

# -----------------------------------------------------------
# PATH RESOLUTION LOGIC
# -----------------------------------------------------------
def collect_run_data(pop, func, algo, matlab_root):
    """Collects final_cost and time for all 10 runs of the algorithm."""
    final_costs = []
    times = []

    for r in range(10):
        run_folder = f"run_{r}"

        if algo in MATLAB_ALGOS:
            algo_dir = matlab_root / f"pop_{pop}" / func / algo / run_folder
        else:
            algo_dir = BASE / FPGA_ALGO / f"pop_{pop}" / func / run_folder

        final_path = algo_dir / "final_cost.csv"
        log_path = algo_dir / "log.txt"

        cost = load_final_costs(final_path)
        time = load_time_from_log(log_path)

        if cost is not None:
            final_costs.append(cost)
        if time is not None:
            times.append(time)

    return np.array(final_costs), np.array(times)

# -----------------------------------------------------------
# COMPUTE STATS FOR ONE POPULATION + FUNCTION PAIR
# -----------------------------------------------------------
def compute_statistics(pop, func, matlab_root):
    stats = []

    ref_costs, _ = collect_run_data(pop, func, FPGA_ALGO, matlab_root)

    for algo in ALL_ALGOS:
        costs, times = collect_run_data(pop, func, algo, matlab_root)

        if len(costs) == 0:
            mean = best = std = np.nan
        else:
            mean = float(np.mean(costs))
            best = float(np.min(costs))
            std = float(np.std(costs))

        mean_time = float(np.mean(times)) if len(times) > 0 else np.nan

        if algo == FPGA_ALGO:
            p_value = np.nan
        else:
            try:
                _, p_value = ranksums(ref_costs, costs)
            except Exception:
                p_value = np.nan

        stats.append([
            ALGO_SHORT_NAMES.get(algo, algo),
            mean,
            best,
            std,
            mean_time,
            p_value
        ])

    df = pd.DataFrame(stats, columns=[
        "Algorithm",
        "Mean",
        "Best",
        "Std",
        "Mean_Time",
        "p_value_vs_fpga"
    ])
    return df

# -----------------------------------------------------------
# MAIN ENTRY
# -----------------------------------------------------------
def main():
    matlab_root = BASE / "matlab_software_results"
    print(f"Using MATLAB dataset: {matlab_root}")

    writer = pd.ExcelWriter("MPSoC_Statistics.xlsx", engine="xlsxwriter")

    latex_dir = Path("latex_tables_mpsoc_statistics")
    latex_dir.mkdir(exist_ok=True)

    latex_dir_word = Path("latex_tables_word_ready")
    latex_dir_word.mkdir(exist_ok=True)

    for pop in POP_SIZES:
        for func in FUNCTIONS:
            print(f"Processing pop={pop}, func={func}")

            df = compute_statistics(pop, func, matlab_root)

            sheet = f"p{pop}_{func[:20]}"
            df.to_excel(writer, sheet_name=sheet, index=False)

            func_title = FUNCTION_SHORT_NAMES.get(func, func)
            caption = (
                f"Statistical comparison of optimization results for {func_title} "
                f"at population size {pop}. The FPGA implementation is reported as DE-CCM-FPGA."
            )
            label = f"tab:stats_pop{pop}_{func}"

            latex_code = df_to_latex_table(df, caption, label)
            tex_path = latex_dir / f"{sheet}.tex"
            tex_path.write_text(latex_code, encoding="utf-8")

            # NEW: Word-ready LaTeX version
            word_tex_code = df_to_word_ready_latex(df, caption)
            word_tex_path = latex_dir_word / f"{sheet}_word.tex"
            word_tex_path.write_text(word_tex_code, encoding="utf-8")

    writer.close()
    print("✔ Saved Excel: MPSoC_Statistics.xlsx")
    print(f"✔ Saved LaTeX tables in: {latex_dir.resolve()}")
    print("\n🎉 Statistics + LaTeX tables created successfully.\n")

    # Generate combined table
    combined_table = generate_combined_table(matlab_root)

    combined_path = Path("latex_tables_mpsoc_statistics") / "combined_table.tex"
    combined_path.write_text(combined_table, encoding="utf-8")

    print(f"✔ Saved combined LaTeX table: {combined_path.resolve()}")


if __name__ == "__main__":
    main()