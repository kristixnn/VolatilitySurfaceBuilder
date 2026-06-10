# Volatility Surface Builder

A C++ implementation of an implied volatility surface builder using real market options data. Strips implied volatility from live AAPL options quotes via Newton-Raphson inversion of Black-Scholes, fits a cubic spline across each expiry slice, interpolates a smooth 3D surface, and exports it for Python visualisation.

---

## What this project does

Given a CSV of real options market quotes (pulled from Yahoo Finance), the builder:

1. **Parses and filters** the options chain — removes illiquid rows (zero bid/ask, wide spreads, no open interest, expired contracts)
2. **Applies a moneyness filter** — keeps only strikes within 70%–130% of spot to focus on the liquid part of the surface
3. **Strips implied volatility** from each option's mid price using Newton-Raphson inversion of the Black-Scholes formula
4. **Fits a cubic spline** across strikes for each expiry slice
5. **Interpolates** at any (strike, expiry) point using linear interpolation between adjacent spline slices
6. **Exports** a grid of (strike, expiry, IV) points to CSV for 3D plotting in Python

---

## The math

### Why implied volatility?

Black-Scholes prices an option given a constant volatility `σ`. In practice, if you take real market prices and invert the formula to find the implied `σ` for each option, you get different values for every strike and expiry. This is the **volatility smile** (or skew for equities). The surface is the full 3D picture across all strikes and expiries.

The surface serves as a **quoting and interpolation tool** — traders quote in implied vol because it is more stable and comparable across strikes than raw prices. Given a new strike/expiry, you interpolate the surface and feed that vol back into Black-Scholes to get a price.

### Implied volatility inversion — Newton-Raphson

There is no closed-form inverse of Black-Scholes with respect to `σ`. Given a market price `C_market`, the implied vol is the `σ` that satisfies:

```
BS(S, K, r, σ, T, q) = C_market
```

This is solved iteratively using Newton-Raphson:

```
σ_new = σ_old - (BS(σ_old) - C_market) / Vega(σ_old)
```

Starting from an initial guess (typically 20%), each iteration adjusts `σ` by the pricing error divided by vega (the sensitivity of price to vol). Convergence is fast — typically 5–10 iterations — because vega is smooth and well-behaved near the solution. The solver returns `-1` if vega becomes too small (deep OTM options) or if the price is impossible (below intrinsic value).

### Cubic spline interpolation

For each expiry slice, the known `(strike, impliedVol)` pairs form a set of knot points. A **natural cubic spline** fits a piecewise cubic polynomial through these points such that:

- The curve passes exactly through every knot point
- The first and second derivatives are continuous everywhere
- The second derivative is zero at the endpoints (natural boundary condition)

The second derivatives at each knot are found by solving a tridiagonal system using the **Thomas algorithm** — a specialised O(n) solver for tridiagonal matrices. Once the second derivatives are known, evaluating the spline at any strike is O(log n) via binary search for the enclosing interval.

Between expiry slices, the surface uses **linear interpolation in time** — given a target `T` between two adjacent slices `T₀` and `T₁`, the interpolated vol is:

```
IV(K, T) = IV(K, T₀) + α · (IV(K, T₁) - IV(K, T₀))
where α = (T - T₀) / (T₁ - T₀)
```

### What the surface shape means

A correctly built equity vol surface shows two key features:

- **Skew** — implied vol decreases as strike increases. OTM puts are more expensive than OTM calls because the market prices downside risk higher than upside. The steeper the skew, the more the market fears a crash.
- **Term structure** — implied vol generally increases with time to expiry. Longer-dated options carry more uncertainty. The term structure can invert during stress events.

These features are invisible to Black-Scholes with constant vol — which is exactly why the surface is needed.

---

## Project structure

```
VolatilitySurfaceBuilder/
├── CMakeLists.txt
├── README.md
├── data/
│   ├── raw/
│   │   ├── aapl_options.csv    ← Yahoo Finance download
│   │   └── spot.txt            ← Current spot price
│   └── processed/
│       └── surface_output.csv  ← Interpolated grid for plotting
├── scripts/
│   ├── pull_data.py            ← Downloads options chain from Yahoo Finance
│   └── plot_surface.py         ← 3D matplotlib visualisation
├── src/
│   ├── main.cpp                ← Orchestration: load → filter → solve → export
│   ├── CSVParser.h/cpp         ← Reads and filters Yahoo Finance CSV format
│   ├── IVSolver.h/cpp          ← Newton-Raphson implied vol inversion
│   ├── VolSurface.h/cpp        ← Spline fitting, interpolation, CSV export
│   ├── CubicSpline.h/cpp       ← Natural cubic spline via Thomas algorithm
│   └── Utils.h/cpp             ← Date-to-year-fraction conversion
├── math/                       ← Reused from options pricer
│   ├── blackScholes.h/cpp
│   └── Greeks.h/cpp
└── tests/
    ├── CMakeLists.txt
    ├── testIVSolver.cpp
    ├── testCubicSpline.cpp
    └── testCSVParser.cpp
```

---

## Dependencies

- CMake 3.20+
- C++17 compiler (MSVC, GCC, or Clang)
- Python 3.x with `yfinance`, `pandas`, `matplotlib` for data pull and plotting

Install Python dependencies:
```bash
pip install yfinance pandas matplotlib
```

Catch2 v3 is fetched automatically via CMake FetchContent — no manual installation needed.

---

## Build instructions

```bash
git clone https://github.com/yourusername/vol-surface-builder.git
cd vol-surface-builder
mkdir build && cd build
cmake ..
cmake --build .
```

---

## Running the full pipeline

**Step 1 — Pull live options data from Yahoo Finance:**
```bash
python scripts/pull_data.py
```
This writes `data/raw/aapl_options.csv` and `data/raw/spot.txt`.

**Step 2 — Build the surface:**
```bash
.\build\Debug\vol_surface.exe      # Windows
./build/vol_surface                # Linux/macOS
```

Expected output:
```
Vol Surface Builder
Spot price: 287.51
CSVParser: loaded 312 rows, skipped 2300
Loaded 312 rows before moneyness filter
Rows after moneyness filter: 84
IV solved: 81  failed: 3
VolSurface: built 18 expiry slices
  Strike range:  [200, 375]
  Expiry range:  [0.003, 1.87] years
VolSurface: wrote 1581 points to ../../data/processed/surface_output.csv
Done. Run scripts/plot_surface.py to visualise.
```

**Step 3 — Visualise:**
```bash
python scripts/plot_surface.py
```

---

## Running the tests

```bash
cd build
ctest --output-on-failure

# or directly for full output
.\tests\Debug\tests.exe
```

Expected:
```
All tests passed (45 assertions in 24 test cases)
```

Test coverage:

| File | Tests | What is verified |
|---|---|---|
| testIVSolver.cpp | 8 | Round-trip call/put ATM/OTM/ITM, repricing, edge cases |
| testCubicSpline.cpp | 7 | Knot interpolation, linearity, boundary clamping, validation |
| testCSVParser.cpp | 9 | Filtering logic, field parsing, date conversion, edge cases |

## Output

![AAPL Implied Volatility Surface](assets/surface_output.png)

---

## Key design decisions

**Why filter in `main.cpp` rather than inside `CSVParser`?**
`CSVParser` doesn't know what spot is — its job is reading and cleaning the CSV format, not applying business logic. Filters that depend on external state (spot price, max expiry) belong in the orchestration layer. This keeps each class testable in isolation — the parser tests use fixed CSVs with no spot dependency.

**Why cubic spline rather than linear interpolation?**
Linear interpolation between strikes produces a kinked surface with discontinuous first derivatives — visible as sharp edges in the plot. A cubic spline produces a smooth curve with continuous first and second derivatives, which is more realistic and avoids introducing fake kinks into the surface. The cost is a tridiagonal solve at construction time, which is negligible for the slice sizes involved.

**Why linear interpolation between expiry slices rather than a 2D spline?**
A full 2D spline requires a regular grid — equal strikes across all expiries — which real market data never has. Linear interpolation in time between adjacent spline slices handles the irregular grid naturally. For a more sophisticated approach, SVI parameterization would handle this properly.

**Why Newton-Raphson rather than bisection for IV?**
Bisection is robust but slow — it converges linearly. Newton-Raphson converges quadratically because vega is the exact derivative of price with respect to vol. For a well-behaved call or put away from extreme moneyness, 5–10 iterations is sufficient. The solver falls back gracefully to `-1` when vega is too small to be reliable.

---

## Known limitations

- **Flat vol assumption for interpolation.** Linear interpolation between slices in time is a simplification. A proper arbitrage-free surface would use SVI parameterization — see Gatheral & Jacquier (2014).
- **No arbitrage-free enforcement.** The surface can produce calendar spread or butterfly arbitrage violations in sparse regions. These would need to be detected and corrected for production use.
- **Single underlying, single day.** The pipeline pulls a snapshot — it does not handle term structure shifts between trading days or multiple underlyings.
- **American options excluded.** Yahoo Finance data mixes American and European options. The IV solver uses Black-Scholes (European). American options with early exercise premium would produce slightly incorrect implied vols.
- **Risk-free rate hardcoded.** `r = 0.05` is hardcoded. A production system would bootstrap the rate from the swap curve for each expiry.

---

## References

- Hull, J. — *Options, Futures, and Other Derivatives* — Chapter 18 (Volatility Smiles)
- Gatheral, J. — *The Volatility Surface: A Practitioner's Guide* — Chapters 1–2
- Gatheral & Jacquier (2014) — *Arbitrage-Free SVI Volatility Surfaces* — arXiv:1204.0646
- Black & Scholes (1973) — *The Pricing of Options and Corporate Liabilities* — Journal of Political Economy
- Numerical Recipes in C++ — Chapter 3 (Spline interpolation), Chapter 9 (Root finding)
