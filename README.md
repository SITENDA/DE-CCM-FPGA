# DE-CCM-FPGA

## Differential Evolution with Chebyshev Chaos-Based Mutation  
### Software and FPGA/MPSoC Implementation with Application to Multi-UAV Path Planning

---

## 📌 Overview

This repository provides the **complete research artifacts** for the study:

> *FPGA Acceleration and Application of Differential Evolution with Chebyshev Chaos-Based Mutation (CICMS) to Multi-Objective UAV Path Planning*

It includes:
- The **original software implementation** of the algorithm
- The **hardware-accelerated FPGA/MPSoC implementation**
- A **real-world application** to UAV path planning using OpenStreetMap data
- Supporting tools for **data processing, evaluation, and visualization**

This repository is intended to ensure **full reproducibility** of the results reported in the associated publication.

---

## 🧠 Research Contribution

This work introduces:
- A **Chebyshev Chaos-based mutation strategy (CICMS)** to improve exploration–exploitation balance in Differential Evolution
- A **hardware–software co-design** using FPGA/MPSoC for acceleration
- A **real-world engineering application** in UAV path planning

The FPGA implementation leverages:
- **Vitis HLS**
- **Vivado**
- **Zynq UltraScale+ MPSoC architecture**

Key architectural design (example):

- Memory-bound data structures are optimized using BRAM partitioning  
- Population, fitness, and connectivity structures are mapped to parallel memory blocks  
- Pipeline-friendly layouts are enforced using HLS pragmas  

For instance, memory binding and partitioning are explicitly defined to enable parallel access patterns in the FPGA design :contentReference[oaicite:0]{index=0}.

---

## 📂 Repository Structure

```text
DE-CCM-FPGA/
├── CICMS/                               # Software implementation of DE with Chebyshev chaos mutation
├── de-ccm-fpga/                         # FPGA implementation (general optimization benchmarks)
│   ├── Vitis HLS project/
│   ├── Vivado project/
│   └── Vitis Unified IDE project/
├── de-ccm-fpga-multi-uav-planning/      # FPGA implementation applied to UAV path planning
│   ├── HLS design/
│   ├── Vivado integration/
│   └── MPSoC deployment/
├── software_impl_compared/              # MATLAB implementations of multiple optimization algorithms
│   └── (PSO, DE, GA, GSA, SCA, BA, BH, and CICMS)
├── prep_and_visualization/
│   ├── clean_minicom_output/            # FPGA output decoding, analysis, and statistics generation
│   └── openstreetmap_data/              # Data acquisition and preprocessing for UAV path planning
└── LICENSE

---


## 🔬 1. Software Implementation (CICMS)

The `CICMS/` directory contains the MATLAB implementation of:
- Standard Differential Evolution (DE)
- Chebyshev Chaos-based mutation variant

Includes:
- Benchmark testing (CEC functions)
- Statistical analysis
- Convergence plots

---

## ⚙️ 2. FPGA Implementation

### 2.1 General Optimization (de-ccm-fpga)

Implements CICMS on FPGA using:
- Vitis HLS (algorithm design)
- Vivado (hardware synthesis)
- MPSoC integration

The FPGA design uses:
- Parallel population evaluation
- Memory partitioning for throughput optimization
- On-chip BRAM storage for key data structures

Core memory structures (population, fitness, chaos sequence, etc.) are statically allocated and optimized for hardware execution :contentReference[oaicite:1]{index=1}.

---

### 2.2 UAV Path Planning (de-ccm-fpga-multi-uav-planning)

Extends the FPGA implementation to solve:
- Multi-objective UAV path planning
- Obstacle avoidance using real-world spatial data

Features:
- Discrete waypoint representation
- Connectivity constraints
- Fitness evaluation based on path feasibility and cost

---

## 🌍 3. Data Preparation & Visualization

### 3.1 clean_minicom_output

Processes raw FPGA outputs:
- Serial (minicom) data decoding
- Statistical analysis
- MATLAB vs FPGA comparison
- Automatic LaTeX table generation

---

### 3.2 openstreetmap_data

Handles UAV environment generation:

- Extracts map data from OpenStreetMap
- Converts spatial features (buildings, vegetation, water) into obstacles
- Generates binary files for MPSoC SD card deployment
- Visualizes results

---

## 📊 4. Software Benchmark Comparison

The `software_impl_compared/` directory includes:
- MATLAB implementations of multiple algorithms:
  - PSO
  - GA
  - GSA
  - SCA
  - BA
  - BH
  - DE variants

Used for:
- Benchmark validation
- Performance comparison with FPGA implementation

---

## 🚀 How to Use

### Step 1: Software Experiments
Run MATLAB scripts in:

CICMS/
software_impl_compared/


---

### Step 2: FPGA Workflow

1. Open Vitis HLS project
2. Synthesize and export IP
3. Integrate in Vivado
4. Deploy to MPSoC board via SD card

---

### Step 3: UAV Application

1. Generate obstacle data: prep_and_visualization/openstreetmap_data/

2. Convert to binary format for FPGA

3. Run MPSoC application

---

### Step 4: Post-processing
Use: clean_minicom_output/



2. Convert to binary format for FPGA

3. Run MPSoC application

---

### Step 4: Post-processing

Use:


To:
- Decode results
- Generate plots
- Produce LaTeX tables

---

## 📈 Reproducibility

This repository includes:
- Raw outputs
- Processed results
- Visualization scripts
- LaTeX-ready tables

Enabling full reproduction of:
- Experimental results
- Figures
- Tables in the paper

---

## 📜 License

This project is licensed under the terms provided in the `LICENSE` file.

---

## 📬 Contact

**Amos Sitenda**  
Shandong University of Science and Technology  
Email: amossitenda@gmail.com  

---

## ⭐ Citation

If you use this repository, please cite the associated paper.