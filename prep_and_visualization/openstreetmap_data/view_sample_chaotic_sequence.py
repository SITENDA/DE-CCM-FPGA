import math
import random
import matplotlib.pyplot as plt


TIME_SEED = 90638548


def clamp_unit(v: float) -> float:
    """Clamp value into [-1, 1]."""
    if v > 1.0:
        return 1.0
    if v < -1.0:
        return -1.0
    return v


def generate_chebyshev_sequence(
    max_iter: int,
    seed: int,
    init_x: float = 0.0,
):
    """
    Generate a Chebyshev chaotic sequence using the same logic as the C code.

    If seed != 0:
        x is initialized from U(-0.999999, 0.999999)
    Else:
        init_x is used after safety checks

    Recurrence:
        x_{i+1} = cos((i+1) * acos(x_i)),  i = 0,1,...,max_iter-1
    """
    if max_iter <= 0:
        raise ValueError("max_iter must be > 0")

    low = -0.999999
    high = 0.999999

    if seed != 0:
        rng = random.Random(seed)
        u = rng.random()  # in [0, 1)
        x = low + u * (high - low)
    else:
        if not math.isfinite(init_x):
            init_x = 0.0
        if init_x <= low:
            x = low + 1e-12
        elif init_x >= high:
            x = high - 1e-12
        else:
            x = init_x

    x = clamp_unit(x)

    sequence = []
    x_values = [x]  # includes initial x before recurrence

    for i in range(max_iter):
        ax = clamp_unit(x)
        theta = math.acos(ax)
        nx = math.cos((i + 1) * theta)

        sequence.append(nx)
        x_values.append(nx)
        x = nx

    return sequence, x_values


def main():
    max_iter = 1024
    seq, x_vals = generate_chebyshev_sequence(
        max_iter=max_iter,
        seed=TIME_SEED,
        init_x=0.0,
    )

    print(f"Time Seed: {TIME_SEED}")
    print(f"Generated {len(seq)} chaotic values.")
    print("First 10 values:")
    for i, v in enumerate(seq[:10], start=1):
        print(f"x[{i}] = {v:.12f}")

    # Plot sequence values versus iteration
    plt.figure(figsize=(10, 5))
    plt.plot(range(1, len(seq) + 1), seq, marker="o", markersize=2, linewidth=1)
    plt.xlabel("Iteration")
    plt.ylabel("Chaotic value")
    plt.title("Chebyshev Chaotic Sequence")
    plt.grid(True)
    plt.tight_layout()
    plt.show()

    # Optional phase-style plot: x_n vs x_(n+1)
    plt.figure(figsize=(6, 6))
    plt.scatter(seq[:-1], seq[1:], s=10)
    plt.xlabel(r"$x_n$")
    plt.ylabel(r"$x_{n+1}$")
    plt.title("Chebyshev Map Phase Plot")
    plt.grid(True)
    plt.tight_layout()
    plt.show()


if __name__ == "__main__":
    main()