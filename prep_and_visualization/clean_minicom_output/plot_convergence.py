from pathlib import Path
import matplotlib.pyplot as plt
import pandas as pd

BASE = Path("data/output")

FUNCTION = "rastrigin"
POP = "20"
RUN = "1"  # MATLAB and FPGA both use run_0 ... run_9

MATLAB_ALGO = "CICMS"  # MATLAB algorithm to compare with FPGA


def load_cost(path):
    df = pd.read_csv(path)
    return df["value"].values


def main():

    # -------------------------------
    # MATLAB SOFTWARE RESULTS DIRECTORY
    # -------------------------------
    matlab_root = BASE / "matlab_software_results"

    matlab_cost_path = (
        matlab_root
        / f"pop_{POP}"
        / FUNCTION
        / MATLAB_ALGO         # MATLAB algorithm folder
        / f"run_{RUN}"
        / "best_cost.csv"
    )

    if not matlab_cost_path.exists():
        raise FileNotFoundError(f"❌ MATLAB best_cost.csv missing:\n{matlab_cost_path}")

    matlab_cost = load_cost(matlab_cost_path)

    # -------------------------------
    # FPGA RESULTS — ONLY de_cheb_chaos_fpga
    # -------------------------------
    fpga_cost_path = (
        BASE
        / "de_cheb_chaos_fpga"
        / f"pop_{POP}"
        / FUNCTION
        / f"run_{RUN}"
        / "best_cost.csv"
    )

    if not fpga_cost_path.exists():
        raise FileNotFoundError(f"❌ FPGA best_cost.csv missing:\n{fpga_cost_path}")

    fpga_cost = load_cost(fpga_cost_path)

    # Avoid log(0)
    eps = 1e-12
    matlab_plot = matlab_cost + eps
    fpga_plot = fpga_cost + eps

    # -------------------------
    # PLOT
    # -------------------------
    plt.figure(figsize=(10, 6))

    plt.plot(
        matlab_plot,
        label="MATLAB CICMS (software)",
        linewidth=2
    )

    plt.plot(
        fpga_plot,
        label="FPGA de_cheb_chaos_fpga",
        linewidth=2,
        alpha=0.85
    )

    plt.yscale("log")
    plt.xlabel("Generation", fontsize=12)
    plt.ylabel("Best Cost (log scale)", fontsize=12)
    plt.title(
        f"Convergence — Function={FUNCTION}, Pop={POP}, Run={RUN}",
        fontsize=14
    )
    plt.legend()
    plt.grid(True, which="both", linestyle="--", alpha=0.5)

    plt.tight_layout()
    plt.savefig("convergence_overlay_logscale.png", dpi=300)
    plt.show()


if __name__ == "__main__":
    main()
