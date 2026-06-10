#pragma once
#pragma once

class IVSolver {
public:
    // Returns implied vol, or -1.0 if solver fails to converge
    static double solveCall(double S, double K, double r, double q,
        double T, double marketPrice,
        double initialGuess = 0.20,
        int    maxIter = 100,
        double tolerance = 1e-6);

    static double solvePut(double S, double K, double r, double q,
        double T, double marketPrice,
        double initialGuess = 0.20,
        int    maxIter = 100,
        double tolerance = 1e-6);
private:
    static double newtonRaphson(double S, double K, double r, double q,
        double T, double marketPrice,
        bool isCall, double initialGuess,
        int maxIter, double tolerance);
};