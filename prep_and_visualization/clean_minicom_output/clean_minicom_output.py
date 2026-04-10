import re
from pathlib import Path


# -------------------------------------------------------------------
# Base directories
# -------------------------------------------------------------------
BASE_DIR = Path(__file__).resolve().parent
INPUT_RAW = BASE_DIR / "data" / "input" / "raw_data"

CHEBYSHEV_DIR = INPUT_RAW / "de_cheb_chaos_fpga"
ESCAPE_DIR = INPUT_RAW / "de_cheb_chaos_hybrid"

OUTPUT_BASE = BASE_DIR / "data" / "output"

CPU_TIMER_FREQUENCY = 33333000.0  # 33.333 MHz


# -------------------------------------------------------------------
# Regex patterns
# -------------------------------------------------------------------
# Accept ANY delimiter: — – - � or missing
DASH = r"[—\-–�]"

RE_FUNC_HEADER = re.compile(
    rf"Running\s*Function\s*(\d+)\s*\((.*?)\)\s*{DASH}?\s*Run\s*{DASH}?\s*(\d+)",
    re.IGNORECASE
)

RE_SEED = re.compile(r"Seed:\s*(\d+)")
RE_CHAOS_START = re.compile(r"Logging Chebyshev chaotic sequence")
RE_INDEX_VALUE = re.compile(r"^\s*(\d+),\s*([0-9Ee\+\-\.]+)")
RE_CYCLES = re.compile(r"Cycles Elapsed:\s*(\d+)")
RE_TIME = re.compile(r"Time \(Seconds\):\s*([0-9\.Ee\+\-]+)")
RE_NORM_TIME = re.compile(r"Normalized Time:\s*([0-9\.Ee\+\-]+)")

RE_NUM_DIM = re.compile(r"num_dimensions\s*=\s*(\d+)")
RE_POP_SIZE = re.compile(r"population_size\s*=\s*(\d+)")
RE_MAX_GEN = re.compile(r"max_generations\s*=\s*(\d+)")
RE_WORDS_PER_PKT = re.compile(r"words_per_pkt\s*=\s*(\d+)")
RE_BETA_MIN = re.compile(r"beta_min\s*=\s*([0-9\.]+)")
RE_BETA_MAX = re.compile(r"beta_max\s*=\s*([0-9\.]+)")
RE_PCR = re.compile(r"pCR\s*=\s*([0-9\.]+)")

RE_BEST_COST = re.compile(r"^\d+,best_cost_")
RE_BEST_VECTOR = re.compile(r"^\d+,best_vector_")
RE_FINAL_COST = re.compile(r"^\d+,final_cost_")


# -------------------------------------------------------------------
# Utility: extract population size from filename
# -------------------------------------------------------------------
def extract_pop_size(filename: str):
    m = re.search(r"_pop_(\d+)_", filename)
    return m.group(1) if m else "unknown"


# -------------------------------------------------------------------
# Make directory tree for output
# -------------------------------------------------------------------
def make_run_dirs(category, pop_size, func_name, run_number):
    base = OUTPUT_BASE / category / f"pop_{pop_size}" / func_name / f"run_{run_number}"
    base.mkdir(parents=True, exist_ok=True)
    return {
        "log": base / "log.txt",
        "chaos": base / "chaos_sequence.csv",
        "best_cost": base / "best_cost.csv",
        "best_vector": base / "best_vector.csv",
        "final_cost": base / "final_cost.csv",
    }


# -------------------------------------------------------------------
# Process entire log file containing all functions & runs
# -------------------------------------------------------------------
def process_file(filepath: Path, category: str):
    print(f"\n📝 Processing file: {filepath.name}")

    pop_size = extract_pop_size(filepath.name)

    with open(filepath, "r", encoding="utf-8", errors="ignore") as f:
        lines = f.readlines()

    current_func = None
    current_func_label = None
    current_run = None

    # Per-run data containers
    chaos_values = []
    best_cost_rows = []
    best_vector_rows = []
    final_cost_rows = []
    collecting_chaos = False

    # Metadata per run
    meta = {
        "seed": None,
        "num_dimensions": None,
        "population": None,
        "max_generations": None,
        "words_per_packet": None,
        "beta_min": None,
        "beta_max": None,
        "pcr": None,
        "cycles": None,
        "time_sec": None,
        "norm_time": None,
    }

    def save_run():
        """Save everything collected for this run."""
        if current_func is None or current_run is None:
            return

        out = make_run_dirs(
            category,
            pop_size,
            current_func_label.replace(" ", "_").lower(),
            current_run,
        )

        # ---- write log ----
        with open(out["log"], "w") as log:
            log.write(f"File: {filepath.name}\n")
            log.write(f"Function: {current_func_label}\n")
            log.write(f"Run: {current_run}\n")
            for k, v in meta.items():
                log.write(f"{k}: {v}\n")

        # ---- chaos sequence ----
        with open(out["chaos"], "w") as fchaos:
            fchaos.write("index,value\n")
            for idx, val in chaos_values:
                fchaos.write(f"{idx},{val}\n")

        # ---- best cost ----
        with open(out["best_cost"], "w") as f1:
            f1.write("index,tag,gen,value\n")
            f1.write("\n".join(best_cost_rows))

        # ---- best vector ----
        with open(out["best_vector"], "w") as f2:
            f2.write("index,tag,gen,value\n")
            f2.write("\n".join(best_vector_rows))

        # ---- final cost ----
        with open(out["final_cost"], "w") as f3:
            f3.write("index,tag,gen,value\n")
            f3.write("\n".join(final_cost_rows))

        print(f"✔ Saved: func={current_func_label}, run={current_run}")

    # -------------------------------------------------------------------
    # MAIN PARSING LOOP
    # -------------------------------------------------------------------
    for line in lines:

        # Detect new function/run header
        m = RE_FUNC_HEADER.search(line)
        if m:
            # Save previous run if existed
            save_run()

            # Reset for next run
            current_func = int(m.group(1))
            current_func_label = m.group(2).strip()
            current_run = int(m.group(3))

            chaos_values = []
            best_cost_rows = []
            best_vector_rows = []
            final_cost_rows = []
            collecting_chaos = False

            meta = {k: None for k in meta}

            continue

        # Detect start of chaos sequence block
        if RE_CHAOS_START.search(line):
            collecting_chaos = True
            continue

        # Capture chaos values
        if collecting_chaos:
            if line.startswith("index,value"):
                continue
            mm = RE_INDEX_VALUE.match(line)
            if mm:
                chaos_values.append((mm.group(1), mm.group(2)))
                continue
            else:
                collecting_chaos = False  # end of chaos block

        # Metadata
        if (match := RE_SEED.search(line)):            meta["seed"] = match.group(1)
        if (match := RE_NUM_DIM.search(line)):         meta["num_dimensions"] = match.group(1)
        if (match := RE_POP_SIZE.search(line)):        meta["population"] = match.group(1)
        if (match := RE_MAX_GEN.search(line)):         meta["max_generations"] = match.group(1)
        if (match := RE_WORDS_PER_PKT.search(line)):   meta["words_per_packet"] = match.group(1)
        if (match := RE_BETA_MIN.search(line)):        meta["beta_min"] = match.group(1)
        if (match := RE_BETA_MAX.search(line)):        meta["beta_max"] = match.group(1)
        if (match := RE_PCR.search(line)):             meta["pcr"] = match.group(1)
        if (match := RE_CYCLES.search(line)):          meta["cycles"] = match.group(1)
        if (match := RE_TIME.search(line)):            meta["time_sec"] = match.group(1)
        if (match := RE_NORM_TIME.search(line)):       meta["norm_time"] = match.group(1)

        # CSV data
        if RE_BEST_COST.match(line):
            best_cost_rows.append(line.strip())
        elif RE_BEST_VECTOR.match(line):
            best_vector_rows.append(line.strip())
        elif RE_FINAL_COST.match(line):
            final_cost_rows.append(line.strip())

    # Save last run after loop finishes
    save_run()


# -------------------------------------------------------------------
# Main controller
# -------------------------------------------------------------------
def main():
    categories = {
        "de_cheb_chaos_fpga": CHEBYSHEV_DIR,
        "de_cheb_chaos_hybrid": ESCAPE_DIR,
    }

    for category, folder in categories.items():
        print(f"\n==============================")
        print(f"📁 Category: {category}")
        print(f"Directory: {folder}")
        print("==============================")

        for file in folder.glob("*.log"):
            process_file(file, category)

    print("\n🎉 ALL PROCESSING FINISHED SUCCESSFULLY ✔\n")


if __name__ == "__main__":
    main()
