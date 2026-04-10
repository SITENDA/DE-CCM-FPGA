#!/usr/bin/env python3
# clean_minicom_rastrigin_only.py

import re
from pathlib import Path

# -------------------------------------------------------------------
# Base directories
# -------------------------------------------------------------------
BASE_DIR = Path(__file__).resolve().parent
INPUT_RAW = BASE_DIR / "data" / "input" / "raw_data"

CHEBYSHEV_DIR = INPUT_RAW / "results_chebyshev_chaos_only"
ESCAPE_DIR = INPUT_RAW / "results_escape_mechanism"

OUTPUT_BASE = BASE_DIR / "data" / "output"

# -------------------------------------------------------------------
# Regex patterns (matching new C output format)
# Example:
# ▶ Running Rastrigin — Run 4 — Pop 50
# -------------------------------------------------------------------
RE_RASTRIGIN_HEADER = re.compile(
    r"Running\s+Rastrigin\s*—\s*Run\s+(\d+)\s*—\s*Pop\s+(\d+)",
    re.IGNORECASE
)

RE_SEED = re.compile(r"Seed:\s*(\d+)")
RE_CHAOS_START = re.compile(r"Logging Chebyshev chaotic sequence", re.IGNORECASE)
RE_INDEX_VALUE = re.compile(r"^\s*(\d+),\s*([0-9Ee+\-.]+)")
RE_CYCLES = re.compile(r"Cycles Elapsed:\s*(\d+)")
RE_TIME = re.compile(r"Time \(Seconds\):\s*([0-9Ee+\-.]+)")
RE_NORM_TIME = re.compile(r"Normalized Time:\s*([0-9Ee+\-.]+)")

RE_BEST_COST = re.compile(r"^\d+,best_cost_")
RE_BEST_VECTOR = re.compile(r"^\d+,best_vector_")
RE_FINAL_COST = re.compile(r"^\d+,final_cost_")


# -------------------------------------------------------------------
# Create directory for a specific (pop, run)
# -------------------------------------------------------------------
def make_run_dirs(category, pop_size, run_number):
    base = OUTPUT_BASE / category / f"pop_{pop_size}" / "rastrigin" / f"run_{run_number}"
    base.mkdir(parents=True, exist_ok=True)
    return {
        "log": base / "log.txt",
        "chaos": base / "chaos_sequence.csv",
        "best_cost": base / "best_cost.csv",
        "best_vector": base / "best_vector.csv",
        "final_cost": base / "final_cost.csv",
    }


# -------------------------------------------------------------------
# Process ONE rastrigin-only file
# -------------------------------------------------------------------
def process_file(filepath: Path, category: str):
    if "RASTRIGIN" not in filepath.name.upper():
        print(f"Skipping non-rastrigin file: {filepath.name}")
        return

    print(f"\n📝 Processing Rastrigin file: {filepath.name}")

    with open(filepath, "r", encoding="utf-8", errors="ignore") as f:
        lines = f.readlines()

    run_id = None
    pop_size = None

    chaos_values = []
    best_cost_rows = []
    best_vector_rows = []
    final_cost_rows = []
    collecting_chaos = False

    meta = {
        "seed": None,
        "cycles": None,
        "time_sec": None,
        "norm_time": None,
    }

    def save_run():
        if pop_size is None or run_id is None:
            return

        out = make_run_dirs(category, pop_size, run_id)

        # Save metadata log
        with open(out["log"], "w") as log:
            log.write(f"File: {filepath.name}\n")
            log.write(f"Function: rastrigin\n")
            log.write(f"Run: {run_id}\n")
            log.write(f"Pop: {pop_size}\n")
            for k, v in meta.items():
                log.write(f"{k}: {v}\n")

        # Chaos sequence
        with open(out["chaos"], "w") as f:
            f.write("index,value\n")
            for idx, val in chaos_values:
                f.write(f"{idx},{val}\n")

        # Best cost CSV
        with open(out["best_cost"], "w") as f:
            f.write("index,tag,gen,value\n")
            f.write("\n".join(best_cost_rows))

        # Best vector CSV
        with open(out["best_vector"], "w") as f:
            f.write("index,tag,gen,value\n")
            f.write("\n".join(best_vector_rows))

        # Final cost CSV
        with open(out["final_cost"], "w") as f:
            f.write("index,tag,gen,value\n")
            f.write("\n".join(final_cost_rows))

        print(f"✔ Saved pop={pop_size} run={run_id}")

    # -------------------------------------------------------------------
    # Parsing loop
    # -------------------------------------------------------------------
    for line in lines:

        # Detect beginning of a new run
        m = RE_RASTRIGIN_HEADER.search(line)
        if m:
            # Save previous run
            save_run()

            run_id = int(m.group(1))
            pop_size = int(m.group(2))

            chaos_values = []
            best_cost_rows = []
            best_vector_rows = []
            final_cost_rows = []
            collecting_chaos = False
            meta = {k: None for k in meta}

            continue

        # Detect chaos sequence start
        if RE_CHAOS_START.search(line):
            collecting_chaos = True
            continue

        if collecting_chaos:
            mm = RE_INDEX_VALUE.match(line)
            if mm:
                chaos_values.append((mm.group(1), mm.group(2)))
                continue
            else:
                collecting_chaos = False

        # Metadata extraction
        if (m := RE_SEED.search(line)): meta["seed"] = m.group(1)
        if (m := RE_CYCLES.search(line)): meta["cycles"] = m.group(1)
        if (m := RE_TIME.search(line)): meta["time_sec"] = m.group(1)
        if (m := RE_NORM_TIME.search(line)): meta["norm_time"] = m.group(1)

        # CSV rows
        if RE_BEST_COST.match(line): best_cost_rows.append(line.strip())
        elif RE_BEST_VECTOR.match(line): best_vector_rows.append(line.strip())
        elif RE_FINAL_COST.match(line): final_cost_rows.append(line.strip())

    # Save last run
    save_run()


# -------------------------------------------------------------------
# Main
# -------------------------------------------------------------------
def main():
    categories = {
        "results_chebyshev_chaos_only": CHEBYSHEV_DIR,
        "results_escape_mechanism": ESCAPE_DIR,
    }

    for category, folder in categories.items():
        print(f"\n==============================")
        print(f"📁 Category: {category}")
        print(f"Folder: {folder}")
        print("==============================")

        for file in sorted(folder.glob("*.log")):
            process_file(file, category)

    print("\n🎉 ALL RASTRIGIN PROCESSING FINISHED ✔\n")


if __name__ == "__main__":
    main()
