#!/usr/bin/env bash

# --------------------------------------------
# 1. Prompt the user for the population size
# --------------------------------------------
read -p "Enter the population size (20, 30, 40, 50 or 100, MAX 128): " POP_SIZE

# Validate input
if ! [[ "$POP_SIZE" =~ ^[0-9]+$ ]]; then
    echo "❌ Error: Invalid population size entered. Exiting."
    exit 1
fi

# --------------------------------------------
# 2. Create a common log directory if missing
# --------------------------------------------
LOG_DIR="./mpsochost_logs"

if [ ! -d "$LOG_DIR" ]; then
    echo "📂 Creating log directory: $LOG_DIR"
    mkdir -p "$LOG_DIR"
fi

# --------------------------------------------
# 3. Build filename inside the log directory
# Format:
#   mpsochost_popXX_YYYY-MM-DD_HH-MM_ALL_FUNCS_ALL_RUNS.log
# --------------------------------------------
FILENAME="${LOG_DIR}/mpsochost_pop_${POP_SIZE}_$(date +%F_%H-%M)_ALL_FUNCS_ALL_RUNS_raw.log"

echo "📄 Logging output to: $FILENAME"

# --------------------------------------------
# 4. Launch minicom and capture output
# --------------------------------------------
sudo minicom zynq -C "$FILENAME"

