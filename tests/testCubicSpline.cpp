#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "CubicSpline.h"
#include <cmath>

using namespace Catch::Matchers;

// ── Interpolation correctness ──────────────────────────────────────

TEST_CASE("Spline passes through all knot points exactly", "[spline][interpolation]") {
    std::vector<double> x = { 90, 100, 110, 120, 130 };
    std::vector<double> y = { 0.30, 0.25, 0.22, 0.23, 0.27 };
    CubicSpline spline(x, y);

    for (int i = 0; i < (int)x.size(); i++)
        REQUIRE_THAT(spline.evaluate(x[i]), WithinAbs(y[i], 1e-10));
}

TEST_CASE("Spline interpolates between knots smoothly", "[spline][interpolation]") {
    std::vector<double> x = { 100, 110, 120, 130 };
    std::vector<double> y = { 0.25, 0.22, 0.23, 0.26 };
    CubicSpline spline(x, y);

    // Value at midpoint should be between its two neighbours
    double mid = spline.evaluate(115);
    REQUIRE(mid > 0.19);
    REQUIRE(mid < 0.27);
}

TEST_CASE("Spline on linear data returns linear values", "[spline][interpolation]") {
    // A cubic spline fitted to perfectly linear data must reproduce
    // the line exactly — second derivatives are all zero
    std::vector<double> x = { 0, 1, 2, 3, 4 };
    std::vector<double> y = { 0.10, 0.15, 0.20, 0.25, 0.30 };
    CubicSpline spline(x, y);

    REQUIRE_THAT(spline.evaluate(0.5), WithinAbs(0.125, 1e-10));
    REQUIRE_THAT(spline.evaluate(1.5), WithinAbs(0.175, 1e-10));
    REQUIRE_THAT(spline.evaluate(2.5), WithinAbs(0.225, 1e-10));
}

// ── Boundary behaviour ─────────────────────────────────────────────

TEST_CASE("Spline clamps at left boundary", "[spline][boundary]") {
    std::vector<double> x = { 100, 110, 120 };
    std::vector<double> y = { 0.30, 0.25, 0.22 };
    CubicSpline spline(x, y);

    // Querying below the range should return the first y value
    REQUIRE_THAT(spline.evaluate(90), WithinAbs(0.30, 1e-10));
    REQUIRE_THAT(spline.evaluate(50), WithinAbs(0.30, 1e-10));
}

TEST_CASE("Spline clamps at right boundary", "[spline][boundary]") {
    std::vector<double> x = { 100, 110, 120 };
    std::vector<double> y = { 0.30, 0.25, 0.22 };
    CubicSpline spline(x, y);

    REQUIRE_THAT(spline.evaluate(130), WithinAbs(0.22, 1e-10));
    REQUIRE_THAT(spline.evaluate(200), WithinAbs(0.22, 1e-10));
}

// ── Input validation ───────────────────────────────────────────────

TEST_CASE("Spline throws on fewer than 2 points", "[spline][validation]") {
    REQUIRE_THROWS(CubicSpline({ 100 }, { 0.25 }));
    REQUIRE_THROWS(CubicSpline({}, {}));
}

TEST_CASE("Spline throws on mismatched x and y size", "[spline][validation]") {
    REQUIRE_THROWS(CubicSpline({ 100, 110, 120 }, { 0.25, 0.22 }));
}

TEST_CASE("Spline works with minimum 2 points", "[spline][boundary]") {
    // Two points — spline degenerates to linear interpolation
    CubicSpline spline({ 100, 120 }, { 0.25, 0.21 });
    REQUIRE_THAT(spline.evaluate(110), WithinAbs(0.23, 1e-10));
}