import os
import pandas as pd
import matplotlib.pyplot as plt

# -------------------------------------------------
# Output directory
# -------------------------------------------------
OUT_DIR = "plots/pop_init"
os.makedirs(OUT_DIR, exist_ok=True)

# Load CSV
df = pd.read_csv("search_space.csv")

# =================================================
# 1) Scatter colored by arc
# =================================================
plt.figure(figsize=(8, 8))

sc = plt.scatter(
    df["x"], df["y"],
    c=df["arc"],
    cmap="viridis",
    s=20
)

plt.colorbar(sc, label="Arc index")
plt.xlabel("X")
plt.ylabel("Y")
plt.title("Search Space Visualization (Colored by Arc)")
plt.axis("equal")
plt.grid(True)

plt.savefig(
    f"{OUT_DIR}/search_space_scatter_by_arc.png",
    dpi=300,
    bbox_inches="tight"
)
plt.show()

# =================================================
# 2) Arc-wise distribution
# =================================================
plt.figure(figsize=(8, 8))

for arc, g in df.groupby("arc"):
    plt.plot(g["x"], g["y"], ".", label=f"arc {arc}")

plt.xlabel("X")
plt.ylabel("Y")
plt.title("Search Space (Arc-wise Distribution)")
plt.axis("equal")
plt.grid(True)
plt.legend(ncol=2, fontsize=8)

plt.savefig(
    f"{OUT_DIR}/search_space_arc_wise_distribution.png",
    dpi=300,
    bbox_inches="tight"
)
plt.show()

# =================================================
# 3) Radius vs arc index
# =================================================
plt.figure(figsize=(10, 4))

plt.scatter(df["arc"], df["r"], s=10)
plt.xlabel("Arc index")
plt.ylabel("Radius r")
plt.title("Radius vs Arc Index")
plt.grid(True)

plt.savefig(
    f"{OUT_DIR}/radius_vs_arc_index.png",
    dpi=300,
    bbox_inches="tight"
)
plt.show()

# =================================================
# 4) Theta vs arc index
# =================================================
plt.figure(figsize=(10, 4))

plt.scatter(df["arc"], df["theta"], s=10)
plt.xlabel("Arc index")
plt.ylabel("Theta (radians)")
plt.title("Angular Distribution per Arc")
plt.grid(True)

plt.savefig(
    f"{OUT_DIR}/theta_vs_arc_index.png",
    dpi=300,
    bbox_inches="tight"
)
plt.show()

# =================================================
# 5) Polar plot
# =================================================
plt.figure(figsize=(8, 8))
ax = plt.subplot(111, projection="polar")

ax.scatter(
    df["theta"],
    df["r"],
    c=df["arc"],
    cmap="viridis",
    s=15
)

ax.set_title("Polar View of Search Space", pad=20)

plt.savefig(
    f"{OUT_DIR}/search_space_polar_view.png",
    dpi=300,
    bbox_inches="tight"
)
plt.show()
