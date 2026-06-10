import pandas as pd
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d import Axes3D
import os
import sys

INPUT = os.path.join(os.path.dirname(__file__), "../data/processed/surface_output.csv")

def plot(input_path: str) -> None:
    if not os.path.exists(input_path):
        print(f"File not found: {input_path}")
        print("Run the C++ builder first to generate surface_output.csv")
        sys.exit(1)

    df = pd.read_csv(input_path)

    # Expects columns: strike, expiry, impliedVol
    required = {"strike", "expiry", "impliedVol"}
    if not required.issubset(df.columns):
        print(f"CSV must have columns: {required}")
        print(f"Got: {list(df.columns)}")
        sys.exit(1)

    # Drop any failed IV rows (solver returns -1)
    df = df[df["impliedVol"] > 0].copy()
    print(f"Plotting {len(df)} points")

    fig = plt.figure(figsize=(12, 7))
    ax  = fig.add_subplot(111, projection="3d")

    scatter = ax.scatter(
        df["strike"],
        df["expiry"],
        df["impliedVol"] * 100,   # convert to percentage
        c=df["impliedVol"],
        cmap="viridis",
        s=15
    )

    ax.set_xlabel("Strike")
    ax.set_ylabel("Time to Expiry (years)")
    ax.set_zlabel("Implied Vol (%)")
    ax.set_title("AAPL Implied Volatility Surface")

    plt.colorbar(scatter, ax=ax, shrink=0.5, label="IV")
    plt.tight_layout()

    output_img = INPUT.replace(".csv", ".png")
    plt.savefig(output_img, dpi=150)
    print(f"Saved plot to {output_img}")
    plt.show()

if __name__ == "__main__":
    plot(INPUT)
