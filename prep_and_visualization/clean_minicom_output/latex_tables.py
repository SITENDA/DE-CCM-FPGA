import pandas as pd

df = pd.read_excel("MATLAB_FPGA_STATISTICS.xlsx")

def to_latex(df):
    return df.to_latex(
        index=False,
        float_format="%.3e",
        column_format="l l r r r r r r r r",
        escape=False
    )

with open("results_table.tex", "w") as f:
    f.write(to_latex(df))

print("✔ LaTeX table saved → results_table.tex")
