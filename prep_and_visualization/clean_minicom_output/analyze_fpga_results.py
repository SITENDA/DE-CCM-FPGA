from pathlib import Path

BASE = Path("data/output")

FUNCTIONS = [
    "sphere", "schwefel_1_2", "schwefel_2_21", "schwefel_2_22",
    "rosenbrock", "dixon_price", "rastrigin", "ackley"
]

FUNCTION_LABELS = {
    "ackley": "F1",
    "dixon_price": "F2",
    "rastrigin": "F3",
    "rosenbrock": "F4",
    "schwefel_1_2": "F5",
    "schwefel_2_21": "F6",
    "schwefel_2_22": "F7",
    "sphere": "F8",
}

# **ONLY ONE FPGA CATEGORY NOW**
CATEGORIES = {
    "de_cheb_chaos_fpga": "DE-CCM-FPGA"
}

POP_SIZES = ["20", "30", "40", "50", "100"]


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

    time = None
    with open(log_path, "r") as f:
        for line in f:
            # Accept either "norm_time:" or "Normalized Time:"
            if "norm_time:" in line or "Normalized Time" in line:
                try:
                    time = float(line.split()[-1])
                except:
                    time = None
                break

    return time

from pathlib import Path
import numpy as np
import pandas as pd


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
    if x is None or (isinstance(x, float) and np.isnan(x)):
        return "--"
    return f"{float(x):.5e}"

def fmt_sci_3(x):
    if x is None or (isinstance(x, float) and np.isnan(x)):
        return "--"
    return f"{float(x):.3e}"


def fmt_fixed(x):
    if x is None or (isinstance(x, float) and np.isnan(x)):
        return "--"
    return f"{float(x):.3f}"


def dataframe_to_compact_latex(df: pd.DataFrame, category_name: str) -> str:
    lines = []

    lines.append(r"\begin{table*}[htbp!]")
    lines.append(r"\centering")
    lines.append(
        r"\caption{Performance of the proposed DE-CCM FPGA implementation across benchmark functions and population sizes. "
        r"Function labels are defined as: F1 Ackley, F2 Dixon\_Price, F3 Rastrigin, F4 Rosenbrock, "
        r"F5 Schwefel\_1\_2, F6 Schwefel\_2\_21, F7 Schwefel\_2\_22, and F8 Sphere.}"
    )
    lines.append(r"\label{tab:fpga_results_summary_compact}")
    lines.append(r"\scriptsize")
    lines.append(r"\setlength{\tabcolsep}{3.5pt}")
    lines.append(r"\renewcommand{\arraystretch}{0.95}")
    lines.append(r"\begin{tabular}{|llrrrr|llrrrr|}")
    lines.append(r"\toprule")
    lines.append(r"Pop & Func. & Mean & Best & Std & Mean Time & Pop & Func. & Mean & Best & Std & Mean Time \\")
    lines.append(r"\midrule")

    for pop in POP_SIZES:
        sub = df[df["Population"] == int(pop)]

        # Ensure correct order F1–F8
        sub = sub.sort_values("Function")

        rows = sub.to_dict("records")

        for i in range(0, len(rows), 2):
            left = rows[i]
            right = rows[i+1] if i+1 < len(rows) else None

            def format_side(row):
                return (
                    f"{row['Population']} & "
                    f"{FUNCTION_LABELS[row['Function']]} & "
                    f"{fmt_sci(row['Mean'])} & "
                    f"{fmt_fixed(row['Best'])} & "
                    f"{fmt_sci_3(row['Std'])} & "
                    f"{fmt_fixed(row['Mean_Time'])}"
                )

            if right:
                line = format_side(left) + " & " + format_side(right) + r" \\"
            else:
                line = format_side(left) + r" & & & & & & \\"

            lines.append(line)

    lines.append(r"\bottomrule")
    lines.append(r"\end{tabular}")
    lines.append(r"\end{table*}")

    return "\n".join(lines)

def analyze_category(category_dir, category_name):
    excel_rows = []

    for pop in POP_SIZES:
        pop_dir = category_dir / f"pop_{pop}"
        if not pop_dir.exists():
            continue

        for func in FUNCTIONS:
            func_dir = pop_dir / func
            if not func_dir.exists():
                continue

            final_values = []
            time_values = []

            # Read all runs (0 to 9)
            for run_id in range(10):
                run_dir = func_dir / f"run_{run_id}"
                if not run_dir.exists():
                    continue

                fval = load_final_cost(run_dir)
                tval = load_time(run_dir)

                if fval is not None:
                    final_values.append(fval)
                if tval is not None:
                    time_values.append(tval)

            if len(final_values) == 0:
                continue

            final_values = np.array(final_values, dtype=float)
            time_values = np.array(time_values, dtype=float) if len(time_values) > 0 else np.array([])

            mean_val = float(np.mean(final_values))
            best_val = float(np.min(final_values))
            std_val = float(np.std(final_values))
            mean_time = float(np.mean(time_values)) if len(time_values) > 0 else np.nan

            excel_rows.append([
                category_name,
                pop,
                func,
                mean_val,
                best_val,
                std_val,
                mean_time
            ])

    df = pd.DataFrame(excel_rows, columns=[
        "Category", "Population", "Function",
        "Mean", "Best", "Std", "Mean_Time"
    ])

    # Optional: sort neatly
    df["Population"] = df["Population"].astype(int)
    df = df.sort_values(["Population", "Function"]).reset_index(drop=True)

    # Save Excel
    out_xls = f"FPGA_RESULTS_SUMMARY_{category_name}.xlsx"
    df.to_excel(out_xls, index=False)
    print(f"✔ Saved Excel: {out_xls}")

    # Save LaTeX
    out_tex = f"FPGA_RESULTS_SUMMARY_{category_name}.tex"
    latex_table = dataframe_to_compact_latex(df, category_name)
    Path(out_tex).write_text(latex_table, encoding="utf-8")
    print(f"✔ Saved LaTeX: {out_tex}")

    return df

def main():
    for folder_name, legend_name in CATEGORIES.items():
        category_dir = BASE / folder_name
        analyze_category(category_dir, legend_name)

    print("\n🎉 FPGA statistical analysis complete.")


if __name__ == "__main__":
    main()
