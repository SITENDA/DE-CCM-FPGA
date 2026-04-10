##   pop_init_strategy/visualize_new_uav_search_space.py

import os

import matplotlib.pyplot as plt
import matplotlib.patches as patches

# -------------------------------------------------
# Output directory
# -------------------------------------------------
OUT_DIR = "plots/pop_init"
os.makedirs(OUT_DIR, exist_ok=True)

def visualize_new_uav_search_space(
    start,
    target,
    num_dims=30,
    margin_ratio=0.15,
    show_dim_labels=False
):
    """
    Visualize UAV search space partitioned into DE dimensions.

    Parameters
    ----------
    start : tuple (xs, ys)
    target : tuple (xt, yt)
    num_dims : int
        Number of DE dimensions (default = 30)
    margin_ratio : float
        Extra margin as fraction of bounding box (default = 0.15)
    show_dim_labels : bool
        If True, label each dimension
    """

    xs, ys = start
    xt, yt = target

    # -----------------------------------
    # 1. Base bounding box
    # -----------------------------------
    xmin0, xmax0 = min(xs, xt), max(xs, xt)
    ymin0, ymax0 = min(ys, yt), max(ys, yt)

    x_margin = margin_ratio * (xmax0 - xmin0)
    y_margin = margin_ratio * (ymax0 - ymin0)

    xmin = xmin0 - x_margin
    xmax = xmax0 + x_margin
    ymin = ymin0 - y_margin
    ymax = ymax0 + y_margin

    width = xmax - xmin
    dx = width / num_dims

    # -----------------------------------
    # 2. Plot setup
    # -----------------------------------
    fig, ax = plt.subplots(figsize=(10, 6))

    # Search space rectangle
    rect = patches.Rectangle(
        (xmin, ymin),
        width,
        ymax - ymin,
        linewidth=2,
        edgecolor="black",
        facecolor="none",
        label="Search Space"
    )
    ax.add_patch(rect)

    # -----------------------------------
    # 3. Dimension partitions
    # -----------------------------------
    for d in range(num_dims):
        x_d = xmin + d * dx
        ax.plot([x_d, x_d], [ymin, ymax],
                linestyle="--", linewidth=0.8, color="gray")

        if show_dim_labels:
            ax.text(
                x_d + dx / 2,
                ymax,
                f"D{d}",
                ha="center",
                va="bottom",
                fontsize=7,
                rotation=90
            )

    # Last boundary
    ax.plot([xmax, xmax], [ymin, ymax],
            linestyle="--", linewidth=0.8, color="gray")

    # -----------------------------------
    # 4. Start & Target
    # -----------------------------------
    ax.scatter(xs, ys, c="green", s=80, marker="o", label="Start")
    ax.scatter(xt, yt, c="red", s=80, marker="X", label="Target")

    ax.text(xs, ys, "  Start", color="green", fontsize=9)
    ax.text(xt, yt, "  Target", color="red", fontsize=9)

    # -----------------------------------
    # 5. Formatting
    # -----------------------------------
    ax.set_aspect("equal", adjustable="box")
    ax.set_xlim(xmin - 0.05 * width, xmax + 0.05 * width)
    ax.set_ylim(ymin - 0.05 * (ymax - ymin), ymax + 0.05 * (ymax - ymin))
    ax.set_xlabel("X")
    ax.set_ylabel("Y")
    ax.set_title("UAV Search Space Partitioned into DE Dimensions")
    ax.grid(True, linestyle=":", alpha=0.6)
    ax.legend()

    plt.savefig(
        f"{OUT_DIR}/search_space_polar_view.png",
        dpi=300,
        bbox_inches="tight"
    )

    plt.show()
