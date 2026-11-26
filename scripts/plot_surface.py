import os
import sys
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d import Axes3D  # noqa: F401
from scipy.interpolate import griddata

INPUT = os.path.join(os.path.dirname(__file__), "../data/processed/surface_output.csv")

# Full surface view
AUTO_FOCUS_DENSE_REGION = False
FOCUS_QUANTILE_WIDTH = 0.25

# Optional manual bounds (set to None to use full data range)
STRIKE_MIN = None
STRIKE_MAX = None
EXPIRY_MIN = None
EXPIRY_MAX = None

# Surface filling & overshoot guardrails
GRID_SIZE = 80
FILL_GAPS = True          # True fills across empty strike/expiry regions; False leaves gaps masked
Z_MIN_PCT = 1.0           # prevent cubic interpolation overshoot into <= 0% IV
Z_MAX_PCT = 150.0         # cap extreme spline extrapolation spikes (set to None to disable)

ELEV = 22
AZIM = -135


def focus_densest_window(df: pd.DataFrame) -> pd.DataFrame:
    if len(df) < 10:
        return df

    k_min, k_max = df["strike"].min(), df["strike"].max()
    t_min, t_max = df["expiry"].min(), df["expiry"].max()
    dk = max((k_max - k_min) * FOCUS_QUANTILE_WIDTH, 1e-6)
    dt = max((t_max - t_min) * FOCUS_QUANTILE_WIDTH, 1e-6)

    ks = df["strike"].to_numpy()
    ts = df["expiry"].to_numpy()

    best_count = -1
    best_mask = np.ones(len(df), dtype=bool)

    step = max(1, len(df) // 200)
    for idx in range(0, len(df), step):
        kc, tc = ks[idx], ts[idx]
        mask = (
            (ks >= kc - dk / 2)
            & (ks <= kc + dk / 2)
            & (ts >= tc - dt / 2)
            & (ts <= tc + dt / 2)
        )
        count = int(mask.sum())
        if count > best_count:
            best_count = count
            best_mask = mask

    focused = df[best_mask].copy()
    return focused if len(focused) >= 5 else df


def plot(input_path: str) -> None:
    if not os.path.exists(input_path):
        print(f"File not found: {input_path}")
        print("Run the C++ builder first to generate surface_output.csv")
        sys.exit(1)

    df = pd.read_csv(input_path)

    required = {"strike", "expiry", "impliedVol"}
    if not required.issubset(df.columns):
        print(f"CSV must have columns: {required}")
        print(f"Got: {list(df.columns)}")
        sys.exit(1)

    for col in ("strike", "expiry", "impliedVol"):
        df[col] = pd.to_numeric(df[col], errors="coerce")

    df = df.dropna(subset=["strike", "expiry", "impliedVol"])
    df = df[df["impliedVol"] > 0].copy()

    if AUTO_FOCUS_DENSE_REGION:
        df = focus_densest_window(df)
    else:
        if STRIKE_MIN is not None:
            df = df[df["strike"] >= STRIKE_MIN]
        if STRIKE_MAX is not None:
            df = df[df["strike"] <= STRIKE_MAX]
        if EXPIRY_MIN is not None:
            df = df[df["expiry"] >= EXPIRY_MIN]
        if EXPIRY_MAX is not None:
            df = df[df["expiry"] <= EXPIRY_MAX]
        df = df.copy()

    print(f"Building surface from {len(df)} points")
    if len(df) < 4:
        print("Not enough points to interpolate a 3D surface.")
        return

    x = df["strike"].to_numpy()
    y = df["expiry"].to_numpy()
    z = (df["impliedVol"] * 100.0).to_numpy()

    grid_x, grid_y = np.meshgrid(
        np.linspace(x.min(), x.max(), GRID_SIZE),
        np.linspace(y.min(), y.max(), GRID_SIZE),
    )

    # Smooth interpolation across known points
    grid_z = griddata((x, y), z, (grid_x, grid_y), method="cubic")
    nan_mask = np.isnan(grid_z)
    if np.any(nan_mask):
        grid_z_linear = griddata((x, y), z, (grid_x, grid_y), method="linear")
        grid_z[nan_mask] = grid_z_linear[nan_mask]

    nan_mask = np.isnan(grid_z)
    if np.any(nan_mask):
        grid_z_nearest = griddata((x, y), z, (grid_x, grid_y), method="nearest")
        if FILL_GAPS:
            grid_z[nan_mask] = grid_z_nearest[nan_mask]

    # Clamp spline/interpolation overshoot so IV stays physically positive and bounded
    if Z_MIN_PCT is not None:
        grid_z = np.maximum(grid_z, Z_MIN_PCT)
    if Z_MAX_PCT is not None:
        grid_z = np.minimum(grid_z, Z_MAX_PCT)

    fig = plt.figure(figsize=(12, 7))
    ax = fig.add_subplot(111, projection="3d")

    surf = ax.plot_surface(
        grid_x,
        grid_y,
        grid_z,
        cmap="viridis",
        edgecolor="none",
        alpha=0.95,
        rcount=GRID_SIZE,
        ccount=GRID_SIZE,
    )

    ax.set_xlabel("Strike", labelpad=10)
    ax.set_ylabel("Time to Expiry (years)", labelpad=10)
    ax.set_zlabel("Implied Vol (%)", labelpad=8)
    ax.set_title("AAPL Implied Volatility Surface", pad=14)
    ax.view_init(elev=ELEV, azim=AZIM)

    fig.colorbar(surf, ax=ax, shrink=0.55, label="Implied Vol (%)")
    plt.tight_layout()

    output_img = INPUT.replace(".csv", ".png")
    plt.savefig(output_img, dpi=150)
    print(f"Saved plot to {output_img}")
    plt.show()


if __name__ == "__main__":
    plot(INPUT)