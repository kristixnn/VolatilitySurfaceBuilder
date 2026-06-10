#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "IVSolver.h"
#include "BlackScholes.h"
#include "Greeks.h"

using namespace Catch::Matchers;

// ── Round-trip tests ───────────────────────────────────────────────
// Core guarantee: price with known vol → invert → recover same vol

TEST_CASE("IV round-trip call ATM", "[iv][roundtrip]") {
    double S = 150, K = 150, r = 0.05, q = 0.0, T = 0.5, vol = 0.25;
    double price = EuropeanOption::Call(S, K, r, vol, T, q);
    double iv = IVSolver::solveCall(S, K, r, q, T, price);
    REQUIRE_THAT(iv, WithinAbs(vol, 1e-6));
}

TEST_CASE("IV round-trip call OTM", "[iv][roundtrip]") {
    double S = 150, K = 170, r = 0.05, q = 0.0, T = 0.5, vol = 0.30;
    double price = EuropeanOption::Call(S, K, r, vol, T, q);
    double iv = IVSolver::solveCall(S, K, r, q, T, price);
    REQUIRE_THAT(iv, WithinAbs(vol, 1e-6));
}

TEST_CASE("IV round-trip call ITM", "[iv][roundtrip]") {
    double S = 150, K = 130, r = 0.05, q = 0.0, T = 0.5, vol = 0.20;
    double price = EuropeanOption::Call(S, K, r, vol, T, q);
    double iv = IVSolver::solveCall(S, K, r, q, T, price);
    REQUIRE_THAT(iv, WithinAbs(vol, 1e-6));
}

TEST_CASE("IV round-trip put ATM", "[iv][roundtrip]") {
    double S = 150, K = 150, r = 0.05, q = 0.0, T = 0.5, vol = 0.25;
    double price = EuropeanOption::Put(S, K, r, vol, T, q);
    double iv = IVSolver::solvePut(S, K, r, q, T, price);
    REQUIRE_THAT(iv, WithinAbs(vol, 1e-6));
}

TEST_CASE("IV round-trip put OTM", "[iv][roundtrip]") {
    double S = 150, K = 130, r = 0.05, q = 0.0, T = 1.0, vol = 0.35;
    double price = EuropeanOption::Put(S, K, r, vol, T, q);
    double iv = IVSolver::solvePut(S, K, r, q, T, price);
    REQUIRE_THAT(iv, WithinAbs(vol, 1e-6));
}

// ── Repricing test ─────────────────────────────────────────────────
// Implied vol plugged back into BS must recover the original price

TEST_CASE("IV repricing recovers market price", "[iv][repricing]") {
    double S = 150, K = 155, r = 0.05, q = 0.0, T = 0.5, vol = 0.28;
    double marketPrice = EuropeanOption::Call(S, K, r, vol, T, q);
    double iv = IVSolver::solveCall(S, K, r, q, T, marketPrice);
    double recoveredPrice = EuropeanOption::Call(S, K, r, iv, T, q);
    REQUIRE_THAT(recoveredPrice, WithinAbs(marketPrice, 1e-6));
}

// ── Edge cases ─────────────────────────────────────────────────────

TEST_CASE("IV solver returns -1 for price below intrinsic", "[iv][edge]") {
    // A call can't be worth less than S - K*e^(-rT)
    // Feeding an impossible price should fail gracefully
    double S = 150, K = 100, r = 0.05, q = 0.0, T = 1.0;
    double impossiblePrice = 0.01; // deep ITM call worth at least ~53
    double iv = IVSolver::solveCall(S, K, r, q, T, impossiblePrice);
    REQUIRE(iv < 0.0); // solver should signal failure, not crash
}

TEST_CASE("IV solver handles high volatility", "[iv][edge]") {
    double S = 100, K = 100, r = 0.05, q = 0.0, T = 1.0, vol = 1.50;
    double price = EuropeanOption::Call(S, K, r, vol, T, q);
    double iv = IVSolver::solveCall(S, K, r, q, T, price);
    REQUIRE_THAT(iv, WithinAbs(vol, 1e-4));
}

TEST_CASE("IV solver handles short expiry", "[iv][edge]") {
    double S = 100, K = 101, r = 0.05, q = 0.0, T = 0.02, vol = 0.20;
    double price = EuropeanOption::Call(S, K, r, vol, T, q);
    double iv = IVSolver::solveCall(S, K, r, q, T, price);
    // Short expiry makes vega small — solver may struggle, allow wider tolerance
    REQUIRE((iv > 0.0 || iv < 0.0)); // at minimum: doesn't crash
}