from pathlib import Path
import os

BASE = Path("data/output")

OLD_ROOT = BASE / "results_mpsoc_20251206_113953"
NEW_ROOT = BASE / "matlab_software_results"

# MATLAB run names: run_1 … run_10  → run_0 … run_9
RUN_MAP = {f"run_{i}": f"run_{i-1}" for i in range(1, 11)}  # 1→0, 2→1, ..., 10→9


def rename_runs(algo_path):
    """Rename run_1..run_10 to run_0..run_9 inside an algorithm folder."""
    for old_name, new_name in RUN_MAP.items():
        old_dir = algo_path / old_name
        new_dir = algo_path / new_name

        if old_dir.exists():
            print(f"  Renaming {old_dir} → {new_dir}")
            old_dir.rename(new_dir)


def process_matlab_tree():
    if not OLD_ROOT.exists():
        print("❌ ERROR: MATLAB results folder not found:", OLD_ROOT)
        return

    # Rename top-level directory
    if not NEW_ROOT.exists():
        print(f"\n📁 Renaming MATLAB root folder:\n  {OLD_ROOT} → {NEW_ROOT}")
        OLD_ROOT.rename(NEW_ROOT)

    # Now walk inside the renamed structure
    for pop in NEW_ROOT.glob("pop_*"):
        for func in pop.iterdir():
            if func.is_dir():
                for algo in func.iterdir():
                    if algo.is_dir():
                        print(f"\n➡ Processing {algo}")
                        rename_runs(algo)


def main():
    print("\n🚀 Normalizing MATLAB directory structure...\n")
    process_matlab_tree()
    print("\n🎉 MATLAB directory renaming complete!\n")


if __name__ == "__main__":
    main()
