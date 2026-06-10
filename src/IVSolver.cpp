#include "IVSolver.h"
#include "../math/BlackScholes.h"
#include "../math/Greeks.h"

double IVSolver::newtonRaphson(double S, double K, double r, double q,
    double T, double marketPrice,
    bool isCall, double initialGuess,
    int maxIter, double tolerance) {

    double sigma = initialGuess;

    for (int i = 0; i < maxIter; i++) {
        double price = isCall ? EuropeanOption::Call(S, K, r, sigma, T, q)
            : EuropeanOption::Put(S, K, r, sigma, T, q);

        double diff = price - marketPrice;

        if (std::abs(diff) < tolerance)
            return sigma;

        double vega = Greeks::Vega(S, K, r, sigma, T, q);

       
        if (vega < 1e-10)
            return -1.0;

        sigma -= diff / vega;

        
        if (sigma <= 0.001) sigma = 0.001;
        if (sigma > 10.0)   return -1.0;
    }

    return -1.0; 
}
double IVSolver::solveCall(double S, double K, double r, double q,
    double T, double marketPrice, double initialGuess,
    int maxIter, double tolerance) {
    return newtonRaphson(S, K, r, q, T, marketPrice, true, initialGuess, maxIter, tolerance);
}
double IVSolver::solvePut(double S, double K, double r, double q,
    double T, double marketPrice, double initialGuess,
    int maxIter, double tolerance) {
    return newtonRaphson(S, K, r, q, T, marketPrice, false, initialGuess, maxIter, tolerance);
}