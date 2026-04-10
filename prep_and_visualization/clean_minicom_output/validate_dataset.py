## /home/amos/sw_comparables/clean_minicom_output/validate_dataset.py

from pathlib import Path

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

# NEW unified run structure for both MATLAB + FPGA
RUNS = [f"run_{i}" for i in range(10)]   # run_0 ... run_9

# MATLAB algorithms (software)
MATLAB_ALGOS = ["PSO", "DE", "GA", "GSA", "BA", "BH", "SCA", "CICMS"]

# FPGA algorithm name mapping
FPGA_ALGOS = {
    "CHEBYSHEV_FPGA": "de_cheb_chaos_fpga",
    "HYBRID_FPGA": "de_cheb_chaos_hybrid",
}


def check_file(path):
    """Check whether required file exists."""
    return path.exists()


def validate_algorithm(algo_path, algo_name):
    """Validates required files for each run folder."""
    issues = []

    for run in RUNS:
        run_path = algo_path / run

        if not run_path.exists():
            issues.append(f"Missing run folder: {run}")
            continue

        # Must exist in every run
        best_cost = run_path / "best_cost.csv"
        best_vec = run_path / "best_vector.csv"
        final_cost = run_path / "final_cost.csv"

        if not check_file(best_cost):
            issues.append(f"{run}: Missing best_cost.csv")
        if not check_file(best_vec):
            issues.append(f"{run}: Missing best_vector.csv")
        if not check_file(final_cost):
            issues.append(f"{run}: Missing final_cost.csv")

        # Chaos file required only for CICMS and FPGA variants
        if algo_name in ["CICMS", "CHEBYSHEV_FPGA", "HYBRID_FPGA"]:
            chaos = run_path / "chaos_sequence.csv"
            if not check_file(chaos):
                issues.append(f"{run}: Missing chaos_sequence.csv")

    return issues


def main():
    print("\n🔍 VALIDATING DATASET STRUCTURE (Unified MATLAB + FPGA) ...\n")

    total_expected = 0
    total_missing = 0

    # NEW MATLAB folder name
    matlab_root = BASE / "matlab_software_results"

    if not matlab_root.exists():
        print(f"❌ ERROR: MATLAB results folder not found: {matlab_root}")
        return

    for pop in POP_SIZES:
        print(f"\n==============================")
        print(f"Checking population: pop_{pop}")
        print("==============================")

        for fun in FUNCTIONS:
            fun_ok = True

            # -----------------------------------
            # Validate MATLAB algorithms
            # -----------------------------------
            matlab_fun_path = matlab_root / f"pop_{pop}" / fun

            for algo in MATLAB_ALGOS:
                algo_path = matlab_fun_path / algo
                issues = validate_algorithm(algo_path, algo)

                total_expected += len(RUNS)
                total_missing += len(issues)

                if issues:
                    fun_ok = False
                    print(f"[MATLAB][{pop}][{fun}][{algo}]")
                    for issue in issues:
                        print("  -", issue)

            # -----------------------------------
            # Validate FPGA algorithms
            # -----------------------------------
            for algo_label, folder in FPGA_ALGOS.items():
                fpga_fun_path = BASE / folder / f"pop_{pop}" / fun

                issues = validate_algorithm(fpga_fun_path, algo_label)

                total_expected += len(RUNS)
                total_missing += len(issues)

                if issues:
                    fun_ok = False
                    print(f"[FPGA][{pop}][{fun}][{algo_label}]")
                    for issue in issues:
                        print("  -", issue)

            if fun_ok:
                print(f"[OK] pop={pop} func={fun} — All files present ✔")

    completeness = 100 * (1 - total_missing / total_expected)
    print("\n==============================")
    print(f"OVERALL COMPLETENESS: {completeness:.2f}%")
    print("==============================\n")


if __name__ == "__main__":
    main()
